#pragma once

#include "CoreMinimal.h"
#include "EightBitSynthTypes.generated.h"

UENUM(BlueprintType)
enum class EEightBitWaveShape : uint8
{
	Square = 0 UMETA(DisplayName = "Square"),
	Sawtooth = 1 UMETA(DisplayName = "Sawtooth"),
	Sine = 2 UMETA(DisplayName = "Sine"),
	Noise = 3 UMETA(DisplayName = "Noise")
};

UENUM(BlueprintType)
enum class EEightBitPresetType : uint8
{
	PickupCoin = 0 UMETA(DisplayName = "Pickup/Coin"),
	LaserShoot = 1 UMETA(DisplayName = "Laser/Shoot"),
	Explosion = 2 UMETA(DisplayName = "Explosion"),
	PowerUp = 3 UMETA(DisplayName = "Powerup"),
	HitHurt = 4 UMETA(DisplayName = "Hit/Hurt"),
	Jump = 5 UMETA(DisplayName = "Jump"),
	Click = 6 UMETA(DisplayName = "Click"),
	BlipSelect = 7 UMETA(DisplayName = "Blip/Select"),
	Synth = 8 UMETA(DisplayName = "Synth"),
	Tone = 9 UMETA(DisplayName = "Tone"),
	Random = 10 UMETA(DisplayName = "Random")
};

UENUM(BlueprintType)
enum class EEightBitSampleRateMode : uint8
{
	Rate44100 = 0 UMETA(DisplayName = "44k"),
	Rate22050 = 1 UMETA(DisplayName = "22k"),
	Rate11025 = 2 UMETA(DisplayName = "11k"),
	Rate8000 = 3 UMETA(DisplayName = "8k")
};

UENUM(BlueprintType)
enum class EEightBitBitDepth : uint8
{
	Bits8 = 0 UMETA(DisplayName = "8 bit"),
	Bits16 = 1 UMETA(DisplayName = "16 bit")
};

/**
 * Canonical 22 synthesis sliders + wave shape + output formatting settings
 * for the 8-bit procedural synthesizer.
 */
USTRUCT(BlueprintType)
struct EIGHTBITMETASOUND_API FEightBitSynthParams
{
	GENERATED_BODY()

	// Waveform
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Wave")
	EEightBitWaveShape WaveShape = EEightBitWaveShape::Square;

	// Envelope [0, 1]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Envelope", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EnvAttack = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Envelope", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EnvSustain = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Envelope", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EnvPunch = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Envelope", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EnvDecay = 0.4f;

	// Frequency
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Frequency", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BaseFreq = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Frequency", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FreqLimit = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Frequency", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float FreqRamp = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Frequency", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float FreqDeltaRamp = 0.0f;

	// Vibrato
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Vibrato", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float VibStrength = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Vibrato", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float VibSpeed = 0.0f;

	// Arpeggiation
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Arpeggiation", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float ArpMod = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Arpeggiation", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ArpSpeed = 0.0f;

	// Duty Cycle
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Duty", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Duty = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Duty", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float DutyRamp = 0.0f;

	// Retrigger
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Retrigger", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RepeatSpeed = 0.0f;

	// Flanger
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Flanger", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float FlangerOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Flanger", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float FlangerRamp = 0.0f;

	// Low-Pass Filter
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|LowPass", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LpfFreq = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|LowPass", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float LpfRamp = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|LowPass", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LpfResonance = 0.0f;

	// High-Pass Filter
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|HighPass", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HpfFreq = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|HighPass", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float HpfRamp = 0.0f;

	// Output controls
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Output", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SoundVolume = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Output")
	EEightBitSampleRateMode SampleRateMode = EEightBitSampleRateMode::Rate44100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Output")
	EEightBitBitDepth BitDepth = EEightBitBitDepth::Bits8;

	// Deterministic RNG seed for Noise waveform (-1 uses random seed)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8BitSynth|Output")
	int32 Seed = 1337;

	static constexpr int32 NumFloatParams = 23; // 22 synth params + SoundVolume

	static int32 SampleRateModeToHz(EEightBitSampleRateMode Mode)
	{
		switch (Mode)
		{
		case EEightBitSampleRateMode::Rate44100: return 44100;
		case EEightBitSampleRateMode::Rate22050: return 22050;
		case EEightBitSampleRateMode::Rate11025: return 11025;
		case EEightBitSampleRateMode::Rate8000:  return 8000;
		default: return 44100;
		}
	}

	static EEightBitSampleRateMode HzToSampleRateMode(int32 Hz)
	{
		if (Hz <= 9000)  return EEightBitSampleRateMode::Rate8000;
		if (Hz <= 16000) return EEightBitSampleRateMode::Rate11025;
		if (Hz <= 32000) return EEightBitSampleRateMode::Rate22050;
		return EEightBitSampleRateMode::Rate44100;
	}

	static int32 BitDepthToInt(EEightBitBitDepth Depth)
	{
		return Depth == EEightBitBitDepth::Bits8 ? 8 : 16;
	}

	/** Convert 22 synth sliders + SoundVolume into a canonical 23-float array for MetaSound nodes. */
	TArray<float> ToFloatArray() const
	{
		return TArray<float>{
			EnvAttack, EnvSustain, EnvPunch, EnvDecay,
			BaseFreq, FreqLimit, FreqRamp, FreqDeltaRamp,
			VibStrength, VibSpeed,
			ArpMod, ArpSpeed,
			Duty, DutyRamp,
			RepeatSpeed,
			FlangerOffset, FlangerRamp,
			LpfFreq, LpfRamp, LpfResonance,
			HpfFreq, HpfRamp,
			SoundVolume
		};
	}

	/** Populate fields from a canonical float array (up to 23 elements). */
	void FromFloatArray(const TArray<float>& Values)
	{
		if (Values.Num() <= 0)
		{
			return;
		}
		auto Get = [&Values](int32 Idx, float Fallback) -> float
		{
			return Values.IsValidIndex(Idx) ? Values[Idx] : Fallback;
		};
		EnvAttack     = Get(0, EnvAttack);
		EnvSustain    = Get(1, EnvSustain);
		EnvPunch      = Get(2, EnvPunch);
		EnvDecay      = Get(3, EnvDecay);
		BaseFreq      = Get(4, BaseFreq);
		FreqLimit     = Get(5, FreqLimit);
		FreqRamp      = Get(6, FreqRamp);
		FreqDeltaRamp = Get(7, FreqDeltaRamp);
		VibStrength   = Get(8, VibStrength);
		VibSpeed      = Get(9, VibSpeed);
		ArpMod        = Get(10, ArpMod);
		ArpSpeed      = Get(11, ArpSpeed);
		Duty          = Get(12, Duty);
		DutyRamp      = Get(13, DutyRamp);
		RepeatSpeed   = Get(14, RepeatSpeed);
		FlangerOffset = Get(15, FlangerOffset);
		FlangerRamp   = Get(16, FlangerRamp);
		LpfFreq       = Get(17, LpfFreq);
		LpfRamp       = Get(18, LpfRamp);
		LpfResonance  = Get(19, LpfResonance);
		HpfFreq       = Get(20, HpfFreq);
		HpfRamp       = Get(21, HpfRamp);
		SoundVolume   = Get(22, SoundVolume);
	}

	void ClampParameters()
	{
		EnvAttack     = FMath::Clamp(EnvAttack, 0.0f, 1.0f);
		EnvSustain    = FMath::Clamp(EnvSustain, 0.0f, 1.0f);
		EnvPunch      = FMath::Clamp(EnvPunch, 0.0f, 1.0f);
		EnvDecay      = FMath::Clamp(EnvDecay, 0.0f, 1.0f);
		BaseFreq      = FMath::Clamp(BaseFreq, 0.0f, 1.0f);
		FreqLimit     = FMath::Clamp(FreqLimit, 0.0f, 1.0f);
		FreqRamp      = FMath::Clamp(FreqRamp, -1.0f, 1.0f);
		FreqDeltaRamp = FMath::Clamp(FreqDeltaRamp, -1.0f, 1.0f);
		VibStrength   = FMath::Clamp(VibStrength, 0.0f, 1.0f);
		VibSpeed      = FMath::Clamp(VibSpeed, 0.0f, 1.0f);
		ArpMod        = FMath::Clamp(ArpMod, -1.0f, 1.0f);
		ArpSpeed      = FMath::Clamp(ArpSpeed, 0.0f, 1.0f);
		Duty          = FMath::Clamp(Duty, 0.0f, 1.0f);
		DutyRamp      = FMath::Clamp(DutyRamp, -1.0f, 1.0f);
		RepeatSpeed   = FMath::Clamp(RepeatSpeed, 0.0f, 1.0f);
		FlangerOffset = FMath::Clamp(FlangerOffset, -1.0f, 1.0f);
		FlangerRamp   = FMath::Clamp(FlangerRamp, -1.0f, 1.0f);
		LpfFreq       = FMath::Clamp(LpfFreq, 0.0f, 1.0f);
		LpfRamp       = FMath::Clamp(LpfRamp, -1.0f, 1.0f);
		LpfResonance  = FMath::Clamp(LpfResonance, 0.0f, 1.0f);
		HpfFreq       = FMath::Clamp(HpfFreq, 0.0f, 1.0f);
		HpfRamp       = FMath::Clamp(HpfRamp, -1.0f, 1.0f);
		SoundVolume   = FMath::Clamp(SoundVolume, 0.0f, 1.0f);
	}
};

USTRUCT(BlueprintType)
struct EIGHTBITMETASOUND_API FEightBitRenderResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "8BitSynth")
	TArray<float> NormalizedSamples;

	UPROPERTY(BlueprintReadOnly, Category = "8BitSynth")
	int32 SampleRateHz = 44100;

	UPROPERTY(BlueprintReadOnly, Category = "8BitSynth")
	int32 BitDepth = 8;

	UPROPERTY(BlueprintReadOnly, Category = "8BitSynth")
	int32 NumSamples = 0;

	UPROPERTY(BlueprintReadOnly, Category = "8BitSynth")
	int32 NumClipped = 0;

	UPROPERTY(BlueprintReadOnly, Category = "8BitSynth")
	int32 FileSizeBytes = 0;

	UPROPERTY(BlueprintReadOnly, Category = "8BitSynth")
	float DurationSeconds = 0.0f;

	/** Peak amplitude per bucket, for waveform display. */
	UPROPERTY(BlueprintReadOnly, Category = "8BitSynth")
	TArray<float> WaveformPeaks;

	/** Decimated signed samples, for drawing the actual waveform shape. */
	UPROPERTY(BlueprintReadOnly, Category = "8BitSynth")
	TArray<float> WaveformSamples;
};
