#include "EightBitSynthDSP.h"

#include "HAL/PlatformTime.h"

namespace EightBitDSPPrivate
{
	FORCEINLINE double Cube(double X) { return X * X * X; }
	FORCEINLINE int32 FloorToInt32(double X) { return static_cast<int32>(FMath::FloorToDouble(X)); }
	FORCEINLINE int32 AbsFloorToInt32(double X) { return static_cast<int32>(FMath::Abs(FMath::FloorToDouble(X))); }
	constexpr double TwoPi = 6.283185307179586476925286766559;
}

void FEightBitSynthDSP::InitHeldToneHz(float FrequencyHz, bool bNoise, int32 Seed, float InDutyCycle)
{
 FEightBitSynthParams Tone;
 Tone.WaveShape=bNoise?EEightBitWaveShape::Noise:EEightBitWaveShape::Square; Tone.Seed=Seed & MAX_int32;
 Tone.EnvAttack=0; Tone.EnvSustain=1; Tone.EnvDecay=0;
 Tone.SoundVolume=0.5f;
 Init(Tone,true);
 if(!FMath::IsFinite(FrequencyHz)||FrequencyHz<=0||!FMath::IsFinite(InDutyCycle)||InDutyCycle<.05f||InDutyCycle>.5f) { Stop(); return; }
 // Raw phase increments eight times per 44.1-kHz sample; retain integer-period
 // quantization characteristic of the legacy oscillator, without slider clamping.
 Period=FMath::Max(8.0,352800.0/static_cast<double>(FrequencyHz));
 DutyCycle=InDutyCycle; DutyCycleSlide=0;
 bEnableFrequencyCutoff=false;
 EnvelopeStage=1; EnvelopeElapsed=0; EnvelopeLength[1]=MAX_int32;
 EnvelopePunch=0;
}

void FEightBitSynthDSP::Init(const FEightBitSynthParams& InParams, bool bInApplyFormatCrush)
{
	Params = InParams;
	Params.ClampParameters();
	bApplyFormatCrush = bInApplyFormatCrush;

	const int32 EffectiveSeed = (Params.Seed >= 0) ? Params.Seed : static_cast<int32>(FPlatformTime::Cycles() & 0x7FFFFFFF);
	Rng.Initialize(EffectiveSeed);

	InitForRepeat();

	// Low-pass filter setup
	LpfW = EightBitDSPPrivate::Cube(static_cast<double>(Params.LpfFreq)) * 0.1;
	bEnableLowPassFilter = !FMath::IsNearlyEqual(Params.LpfFreq, 1.0f);
	LpfWSlide = 1.0 + static_cast<double>(Params.LpfRamp) * 0.0001;
	LpfDamping = 5.0 / (1.0 + static_cast<double>(Params.LpfResonance) * static_cast<double>(Params.LpfResonance) * 20.0) * (0.01 + LpfW);
	if (LpfDamping > 0.8)
	{
		LpfDamping = 0.8;
	}
	LpfPos = 0.0;
	LpfVel = 0.0;

	// High-pass filter setup
	HpfW = static_cast<double>(Params.HpfFreq) * static_cast<double>(Params.HpfFreq) * 0.1;
	HpfWSlide = 1.0 + static_cast<double>(Params.HpfRamp) * 0.0003;
	HpfPrev = 0.0;

	// Vibrato setup
	VibratoSpeed = static_cast<double>(Params.VibSpeed) * static_cast<double>(Params.VibSpeed) * 0.01;
	VibratoAmplitude = static_cast<double>(Params.VibStrength) * 0.5;
	VibratoPhase = 0.0;

	// Envelope setup (lengths in 44.1 kHz samples)
	EnvelopeLength[0] = EightBitDSPPrivate::FloorToInt32(static_cast<double>(Params.EnvAttack) * static_cast<double>(Params.EnvAttack) * 100000.0);
	EnvelopeLength[1] = EightBitDSPPrivate::FloorToInt32(static_cast<double>(Params.EnvSustain) * static_cast<double>(Params.EnvSustain) * 100000.0);
	EnvelopeLength[2] = EightBitDSPPrivate::FloorToInt32(static_cast<double>(Params.EnvDecay) * static_cast<double>(Params.EnvDecay) * 100000.0);
	EnvelopePunch = static_cast<double>(Params.EnvPunch);
	EnvelopeStage = 0;
	EnvelopeElapsed = 0;

	// Flanger setup
	FlangerOffset = static_cast<double>(Params.FlangerOffset) * static_cast<double>(Params.FlangerOffset) * 1020.0;
	if (Params.FlangerOffset < 0.0f)
	{
		FlangerOffset = -FlangerOffset;
	}
	FlangerOffsetSlide = static_cast<double>(Params.FlangerRamp) * static_cast<double>(Params.FlangerRamp);
	if (Params.FlangerRamp < 0.0f)
	{
		FlangerOffsetSlide = -FlangerOffsetSlide;
	}
	FMemory::Memzero(FlangerBuffer, sizeof(FlangerBuffer));
	FlangerIndex = 0;

	// Repeat setup
	if (Params.RepeatSpeed == 0.0f)
	{
		RepeatTime = 0;
	}
	else
	{
		const double OneMinusRepeat = 1.0 - static_cast<double>(Params.RepeatSpeed);
		RepeatTime = EightBitDSPPrivate::FloorToInt32(OneMinusRepeat * OneMinusRepeat * 20000.0 + 32.0);
	}

	Gain = FMath::Exp(static_cast<double>(Params.SoundVolume)) - 1.0;

	const int32 TargetRate = FEightBitSynthParams::SampleRateModeToHz(Params.SampleRateMode);
	Summands = FMath::Max(1, BaseSampleRate / TargetRate);
	CrushBitDepth = FEightBitSynthParams::BitDepthToInt(Params.BitDepth);

	RefreshNoiseBuffer();
	Phase = 0;
	SampleIndex44k = 0;

	BlockAverageAccum = 0.0;
	BlockAverageCounter = 0;
	HeldSample = 0.0f;

	ResamplePhase = 0.0;
	PrevResampleSample = 0.0f;
	CurrResampleSample = 0.0f;
	bHasNextResampleSample = false;

	bActive = true;
}

void FEightBitSynthDSP::Stop()
{
	bActive = false;
	HeldSample = 0.0f;
}

void FEightBitSynthDSP::InitForRepeat()
{
	ElapsedSinceRepeat = 0;

	const double BaseF = static_cast<double>(Params.BaseFreq);
	const double LimitF = static_cast<double>(Params.FreqLimit);
	Period = 100.0 / (BaseF * BaseF + 0.001);
	PeriodMax = 100.0 / (LimitF * LimitF + 0.001);
	bEnableFrequencyCutoff = (Params.FreqLimit > 0.0f);
	PeriodMult = 1.0 - EightBitDSPPrivate::Cube(static_cast<double>(Params.FreqRamp)) * 0.01;
	PeriodMultSlide = -EightBitDSPPrivate::Cube(static_cast<double>(Params.FreqDeltaRamp)) * 0.000001;

	DutyCycle = 0.5 - static_cast<double>(Params.Duty) * 0.5;
	DutyCycleSlide = -static_cast<double>(Params.DutyRamp) * 0.00005;

	const double ArpModD = static_cast<double>(Params.ArpMod);
	if (ArpModD >= 0.0)
	{
		ArpeggioMultiplier = 1.0 - (ArpModD * ArpModD) * 0.9;
	}
	else
	{
		ArpeggioMultiplier = 1.0 + (ArpModD * ArpModD) * 10.0;
	}

	if (FMath::IsNearlyEqual(Params.ArpSpeed, 1.0f))
	{
		ArpeggioTime = 0;
	}
	else
	{
		const double OneMinusArp = 1.0 - static_cast<double>(Params.ArpSpeed);
		ArpeggioTime = EightBitDSPPrivate::FloorToInt32(OneMinusArp * OneMinusArp * 20000.0 + 32.0);
	}
}

void FEightBitSynthDSP::RefreshNoiseBuffer()
{
	for (int32 i = 0; i < NoiseBufferSize; ++i)
	{
		NoiseBuffer[i] = static_cast<double>(Rng.FRand()) * 2.0 - 1.0;
	}
}

bool FEightBitSynthDSP::AdvanceRaw44kSample(double& OutRawSample)
{
	OutRawSample = 0.0;

	if (!bActive)
	{
		return false;
	}

	const int32 T = SampleIndex44k++;

	// Repeats (full voice re-initialization, as in the reference generator)
	if (RepeatTime != 0 && ++ElapsedSinceRepeat >= RepeatTime)
	{
		InitForRepeat();
	}

	// Single arpeggio jump
	if (ArpeggioTime != 0 && T >= ArpeggioTime)
	{
		ArpeggioTime = 0;
		Period *= ArpeggioMultiplier;
	}

	// Frequency slide & delta slide
	PeriodMult += PeriodMultSlide;
	Period *= PeriodMult;
	if (Period > PeriodMax)
	{
		Period = PeriodMax;
		if (bEnableFrequencyCutoff)
		{
			bActive = false;
			return false;
		}
	}

	// Vibrato
	double RfPeriod = Period;
	if (VibratoAmplitude > 0.0)
	{
		VibratoPhase += VibratoSpeed;
		RfPeriod = Period * (1.0 + FMath::Sin(VibratoPhase) * VibratoAmplitude);
	}

	int32 IPeriod = EightBitDSPPrivate::FloorToInt32(RfPeriod);
	if (IPeriod < Oversampling)
	{
		IPeriod = Oversampling;
	}

	// Duty cycle slide
	DutyCycle += DutyCycleSlide;
	if (DutyCycle < 0.0)
	{
		DutyCycle = 0.0;
	}
	else if (DutyCycle > 0.5)
	{
		DutyCycle = 0.5;
	}

	// Volume envelope (skip zero-length stages cleanly to prevent 0/0 NaN)
	++EnvelopeElapsed;
	while (EnvelopeStage <= 2)
	{
		if (EnvelopeElapsed <= EnvelopeLength[EnvelopeStage])
		{
			break;
		}
		EnvelopeElapsed = 0;
		if (++EnvelopeStage > 2)
		{
			bActive = false;
			return false;
		}
		// Zero-length stage: fall through and immediately evaluate the next stage
	}

	double EnvVol = 0.0;
	const int32 StageLength = EnvelopeLength[EnvelopeStage];
	const double EnvFrac = (StageLength > 0)
		? (static_cast<double>(EnvelopeElapsed) / static_cast<double>(StageLength))
		: 0.0;

	if (EnvelopeStage == 0)
	{
		EnvVol = EnvFrac;
	}
	else if (EnvelopeStage == 1)
	{
		EnvVol = 1.0 + (1.0 - EnvFrac) * 2.0 * EnvelopePunch;
	}
	else
	{
		EnvVol = 1.0 - EnvFrac;
	}

	// Flanger step
	FlangerOffset += FlangerOffsetSlide;
	int32 IPhase = EightBitDSPPrivate::AbsFloorToInt32(FlangerOffset);
	if (IPhase > (FlangerBufferSize - 1))
	{
		IPhase = FlangerBufferSize - 1;
	}

	if (HpfWSlide != 0.0)
	{
		HpfW *= HpfWSlide;
		if (HpfW < 0.00001)
		{
			HpfW = 0.00001;
		}
		else if (HpfW > 0.1)
		{
			HpfW = 0.1;
		}
	}

	// 8x oversampling loop
	double SampleAccum = 0.0;
	const double InvIPeriod = 1.0 / static_cast<double>(IPeriod);

	for (int32 Si = 0; Si < Oversampling; ++Si)
	{
		double SubSample = 0.0;
		++Phase;
		if (Phase >= IPeriod)
		{
			Phase %= IPeriod;
			if (Params.WaveShape == EEightBitWaveShape::Noise)
			{
				RefreshNoiseBuffer();
			}
		}

		const double Fp = static_cast<double>(Phase) * InvIPeriod;
		switch (Params.WaveShape)
		{
		case EEightBitWaveShape::Square:
			SubSample = (Fp < DutyCycle) ? 0.5 : -0.5;
			break;

		case EEightBitWaveShape::Sawtooth:
			if (Fp < DutyCycle)
			{
				SubSample = (DutyCycle > 1e-9) ? (-1.0 + 2.0 * Fp / DutyCycle) : -1.0;
			}
			else
			{
				const double OneMinusDuty = 1.0 - DutyCycle;
				SubSample = (OneMinusDuty > 1e-9) ? (1.0 - 2.0 * (Fp - DutyCycle) / OneMinusDuty) : 1.0;
			}
			break;

		case EEightBitWaveShape::Sine:
			SubSample = FMath::Sin(Fp * EightBitDSPPrivate::TwoPi);
			break;

		case EEightBitWaveShape::Noise:
		default:
		{
			int32 NoiseIdx = EightBitDSPPrivate::FloorToInt32(static_cast<double>(Phase * NoiseBufferSize) * InvIPeriod);
			NoiseIdx = FMath::Clamp(NoiseIdx, 0, NoiseBufferSize - 1);
			SubSample = NoiseBuffer[NoiseIdx];
			break;
		}
		}

		// One-pole resonant low-pass filter
		const double PrevLpf = LpfPos;
		LpfW *= LpfWSlide;
		if (LpfW < 0.0)
		{
			LpfW = 0.0;
		}
		else if (LpfW > 0.1)
		{
			LpfW = 0.1;
		}

		if (bEnableLowPassFilter)
		{
			LpfVel += (SubSample - LpfPos) * LpfW;
			LpfVel -= LpfVel * LpfDamping;
		}
		else
		{
			LpfPos = SubSample;
			LpfVel = 0.0;
		}
		LpfPos += LpfVel;

		// One-pole high-pass filter
		HpfPrev += LpfPos - PrevLpf;
		HpfPrev -= HpfPrev * HpfW;
		SubSample = HpfPrev;

		// 1024-sample comb flanger
		FlangerBuffer[FlangerIndex & (FlangerBufferSize - 1)] = SubSample;
		SubSample += FlangerBuffer[(FlangerIndex - IPhase + FlangerBufferSize) & (FlangerBufferSize - 1)];
		FlangerIndex = (FlangerIndex + 1) & (FlangerBufferSize - 1);

		SampleAccum += SubSample * EnvVol;
	}

	OutRawSample = SampleAccum;
	return true;
}

bool FEightBitSynthDSP::Step44k(float& OutSample)
{
	if (!bActive)
	{
		OutSample = HeldSample;
		return false;
	}

	double RawSample = 0.0;
	if (!AdvanceRaw44kSample(RawSample))
	{
		OutSample = HeldSample;
		return false;
	}

	// Uncompressed 44.1 kHz / 16-bit output path
	if (!bApplyFormatCrush || (Summands == 1 && CrushBitDepth == 16))
	{
		OutSample = static_cast<float>((RawSample / static_cast<double>(Oversampling)) * Gain);
		return true;
	}

	// Block-average decimation + bit-depth quantization emulation
	BlockAverageAccum += RawSample;
	++BlockAverageCounter;

	if (BlockAverageCounter < Summands)
	{
		OutSample = HeldSample;
		return true;
	}

	const double Averaged = BlockAverageAccum / static_cast<double>(Summands);
	BlockAverageAccum = 0.0;
	BlockAverageCounter = 0;

	float Normalized = static_cast<float>((Averaged / static_cast<double>(Oversampling)) * Gain);
	if (CrushBitDepth == 8)
	{
		bool bClipped = false;
		const uint8 Quantized = QuantizeToUInt8(Normalized, bClipped);
		Normalized = (static_cast<float>(Quantized) / 128.0f) - 1.0f;
	}

	HeldSample = Normalized;
	OutSample = HeldSample;
	return true;
}

void FEightBitSynthDSP::RenderBlock(float HostSampleRate, float* OutBuffer, int32 NumFrames, int32& OutFinishedFrame)
{
	OutFinishedFrame = INDEX_NONE;

	if (!OutBuffer || NumFrames <= 0)
	{
		return;
	}

	if (!bActive)
	{
		FMemory::Memzero(OutBuffer, sizeof(float) * NumFrames);
		return;
	}

	// Exact 1:1 path when the host mixer runs at 44100 Hz
	if (FMath::IsNearlyEqual(HostSampleRate, static_cast<float>(BaseSampleRate), 0.5f))
	{
		for (int32 i = 0; i < NumFrames; ++i)
		{
			float S = 0.0f;
			if (!Step44k(S))
			{
				OutBuffer[i] = HeldSample;
				OutFinishedFrame = i;
				if (i + 1 < NumFrames)
				{
					FMemory::Memzero(&OutBuffer[i + 1], sizeof(float) * (NumFrames - i - 1));
				}
				return;
			}
			OutBuffer[i] = S;
		}
		return;
	}

	// Arbitrary host rate (e.g. 48000 Hz): linear resampling of the 44.1 kHz reference stream
	const double StepRatio = static_cast<double>(BaseSampleRate) / static_cast<double>(HostSampleRate);

	if (!bHasNextResampleSample)
	{
		if (!Step44k(PrevResampleSample))
		{
			FMemory::Memzero(OutBuffer, sizeof(float) * NumFrames);
			OutFinishedFrame = 0;
			return;
		}
		if (!Step44k(CurrResampleSample))
		{
			CurrResampleSample = PrevResampleSample;
		}
		bHasNextResampleSample = true;
		ResamplePhase = 0.0;
	}

	for (int32 i = 0; i < NumFrames; ++i)
	{
		while (ResamplePhase >= 1.0)
		{
			ResamplePhase -= 1.0;
			PrevResampleSample = CurrResampleSample;
			if (!Step44k(CurrResampleSample))
			{
				CurrResampleSample = PrevResampleSample;
				OutBuffer[i] = PrevResampleSample;
				OutFinishedFrame = i;
				if (i + 1 < NumFrames)
				{
					FMemory::Memzero(&OutBuffer[i + 1], sizeof(float) * (NumFrames - i - 1));
				}
				return;
			}
		}

		const float Alpha = static_cast<float>(ResamplePhase);
		OutBuffer[i] = PrevResampleSample + Alpha * (CurrResampleSample - PrevResampleSample);
		ResamplePhase += StepRatio;
	}
}

void FEightBitSynthDSP::RenderOffline(const FEightBitSynthParams& InParams, TArray<float>& OutNormalizedSamples, int32& OutClippedCount)
{
	OutNormalizedSamples.Reset();
	OutClippedCount = 0;

	FEightBitSynthDSP Voice;
	Voice.Init(InParams, /*bInApplyFormatCrush*/ false);

	const int32 TargetRate = FEightBitSynthParams::SampleRateModeToHz(InParams.SampleRateMode);
	const int32 LocalSummands = FMath::Max(1, BaseSampleRate / TargetRate);
	const int32 LocalBitDepth = FEightBitSynthParams::BitDepthToInt(InParams.BitDepth);

	double SampleSum = 0.0;
	int32 NumSummed = 0;

	// Hard cap safety limit: max ~15 seconds at 44.1 kHz
	constexpr int32 Max44kSteps = BaseSampleRate * 15;
	for (int32 Step = 0; Step < Max44kSteps; ++Step)
	{
		double RawSample = 0.0;
		if (!Voice.AdvanceRaw44kSample(RawSample))
		{
			break;
		}

		SampleSum += RawSample;
		if (++NumSummed < LocalSummands)
		{
			continue;
		}

		const double Averaged = SampleSum / static_cast<double>(LocalSummands);
		SampleSum = 0.0;
		NumSummed = 0;

		const float Normalized = static_cast<float>((Averaged / static_cast<double>(Oversampling)) * Voice.Gain);
		OutNormalizedSamples.Add(Normalized);

		bool bClipped = false;
		if (LocalBitDepth == 8)
		{
			QuantizeToUInt8(Normalized, bClipped);
		}
		else
		{
			QuantizeToInt16(Normalized, bClipped);
		}
		if (bClipped)
		{
			++OutClippedCount;
		}
	}
}

uint8 FEightBitSynthDSP::QuantizeToUInt8(float Sample, bool& bOutClipped)
{
	bOutClipped = false;
	int32 Val = EightBitDSPPrivate::FloorToInt32((static_cast<double>(Sample) + 1.0) * 128.0);
	if (Val > 255)
	{
		Val = 255;
		bOutClipped = true;
	}
	else if (Val < 0)
	{
		Val = 0;
		bOutClipped = true;
	}
	return static_cast<uint8>(Val);
}

int16 FEightBitSynthDSP::QuantizeToInt16(float Sample, bool& bOutClipped)
{
	bOutClipped = false;
	int32 Val = EightBitDSPPrivate::FloorToInt32(static_cast<double>(Sample) * 32768.0);
	if (Val >= 32768)
	{
		Val = 32767;
		bOutClipped = true;
	}
	else if (Val < -32768)
	{
		Val = -32768;
		bOutClipped = true;
	}
	return static_cast<int16>(Val);
}
