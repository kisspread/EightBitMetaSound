#include "EightBitPresetLibrary.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace EightBitPresetPrivate
{
	const TCHAR* Base58Alphabet = TEXT("123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz");
	constexpr int32 Base58AlphabetSize = 58;

	FORCEINLINE float Sqr(float X) { return X * X; }
	FORCEINLINE float Cube(float X) { return X * X * X; }

	const TArray<FName>& GetJsonOrder()
	{
		static const TArray<FName> Order = {
			"wave_type",
			"p_env_attack", "p_env_sustain", "p_env_punch", "p_env_decay",
			"p_base_freq", "p_freq_limit", "p_freq_ramp", "p_freq_dramp",
			"p_vib_strength", "p_vib_speed",
			"p_arp_mod", "p_arp_speed",
			"p_duty", "p_duty_ramp",
			"p_repeat_speed",
			"p_pha_offset", "p_pha_ramp",
			"p_lpf_freq", "p_lpf_ramp", "p_lpf_resonance",
			"p_hpf_freq", "p_hpf_ramp"
		};
		return Order;
	}

	void PackParams(const FEightBitSynthParams& P, TArray<uint8>& OutBytes)
	{
		OutBytes.Reset();
		OutBytes.Add(static_cast<uint8>(P.WaveShape));

		const float Values[] = {
			P.EnvAttack, P.EnvSustain, P.EnvPunch, P.EnvDecay,
			P.BaseFreq, P.FreqLimit, P.FreqRamp, P.FreqDeltaRamp,
			P.VibStrength, P.VibSpeed,
			P.ArpMod, P.ArpSpeed,
			P.Duty, P.DutyRamp,
			P.RepeatSpeed,
			P.FlangerOffset, P.FlangerRamp,
			P.LpfFreq, P.LpfRamp, P.LpfResonance,
			P.HpfFreq, P.HpfRamp
		};

		for (float Value : Values)
		{
			uint8 Bits[4];
			FMemory::Memcpy(Bits, &Value, sizeof(float));
			OutBytes.Add(Bits[0]);
			OutBytes.Add(Bits[1]);
			OutBytes.Add(Bits[2]);
			OutBytes.Add(Bits[3]);
		}
	}

	bool UnpackParams(const TArray<uint8>& Bytes, FEightBitSynthParams& OutParams)
	{
		constexpr int32 Expected = 1 + 22 * 4;
		if (Bytes.Num() < Expected)
		{
			return false;
		}

		OutParams.WaveShape = static_cast<EEightBitWaveShape>(FMath::Clamp(static_cast<int32>(Bytes[0]), 0, 3));

		float Values[22];
		for (int32 i = 0; i < 22; ++i)
		{
			uint8 Bits[4] = { Bytes[1 + i * 4], Bytes[2 + i * 4], Bytes[3 + i * 4], Bytes[4 + i * 4] };
			float V = 0.0f;
			FMemory::Memcpy(&V, Bits, sizeof(float));
			Values[i] = V;
		}

		OutParams.EnvAttack = Values[0];
		OutParams.EnvSustain = Values[1];
		OutParams.EnvPunch = Values[2];
		OutParams.EnvDecay = Values[3];
		OutParams.BaseFreq = Values[4];
		OutParams.FreqLimit = Values[5];
		OutParams.FreqRamp = Values[6];
		OutParams.FreqDeltaRamp = Values[7];
		OutParams.VibStrength = Values[8];
		OutParams.VibSpeed = Values[9];
		OutParams.ArpMod = Values[10];
		OutParams.ArpSpeed = Values[11];
		OutParams.Duty = Values[12];
		OutParams.DutyRamp = Values[13];
		OutParams.RepeatSpeed = Values[14];
		OutParams.FlangerOffset = Values[15];
		OutParams.FlangerRamp = Values[16];
		OutParams.LpfFreq = Values[17];
		OutParams.LpfRamp = Values[18];
		OutParams.LpfResonance = Values[19];
		OutParams.HpfFreq = Values[20];
		OutParams.HpfRamp = Values[21];
		OutParams.ClampParameters();
		return true;
	}

	FString Base58Encode(const TArray<uint8>& Bytes)
	{
		int32 LeadingZeros = 0;
		while (LeadingZeros < Bytes.Num() && Bytes[LeadingZeros] == 0)
		{
			++LeadingZeros;
		}

		// Base58 digits, least-significant first
		TArray<uint8> Digits;
		for (int32 i = LeadingZeros; i < Bytes.Num(); ++i)
		{
			int32 Carry = Bytes[i];
			int32 j = 0;
			while (j < Digits.Num() || Carry != 0)
			{
				if (j < Digits.Num())
				{
					const int32 N = Digits[j] * 256 + Carry;
					Digits[j] = static_cast<uint8>(N % Base58AlphabetSize);
					Carry = N / Base58AlphabetSize;
				}
				else
				{
					Digits.Add(static_cast<uint8>(Carry % Base58AlphabetSize));
					Carry /= Base58AlphabetSize;
				}
				++j;
			}
		}

		FString Result;
		for (int32 i = 0; i < LeadingZeros; ++i)
		{
			Result.AppendChar(TEXT('1'));
		}
		for (int32 i = Digits.Num() - 1; i >= 0; --i)
		{
			Result.AppendChar(Base58Alphabet[Digits[i]]);
		}
		return Result;
	}

	bool Base58Decode(const FString& Code, TArray<uint8>& OutBytes)
	{
		OutBytes.Reset();
		if (Code.IsEmpty())
		{
			return false;
		}

		int32 LeadingOnes = 0;
		while (LeadingOnes < Code.Len() && Code[LeadingOnes] == TEXT('1'))
		{
			++LeadingOnes;
		}

		// Big-endian byte accumulator
		TArray<uint8> Bytes;
		for (int32 i = LeadingOnes; i < Code.Len(); ++i)
		{
			const TCHAR* FoundChar = FCString::Strchr(Base58Alphabet, Code[i]);
			if (!FoundChar)
			{
				return false;
			}
			const int32 Idx = static_cast<int32>(FoundChar - Base58Alphabet);
			if (Idx < 0 || Idx >= Base58AlphabetSize)
			{
				return false;
			}

			int32 Carry = Idx;
			int32 j = 0;
			while (j < Bytes.Num() || Carry != 0)
			{
				if (j < Bytes.Num())
				{
					const int32 N = Bytes[j] * Base58AlphabetSize + Carry;
					Bytes[j] = static_cast<uint8>(N & 0xFF);
					Carry = N >> 8;
				}
				else
				{
					Bytes.Add(static_cast<uint8>(Carry & 0xFF));
					Carry >>= 8;
				}
				++j;
			}
		}

		OutBytes.Reserve(LeadingOnes + Bytes.Num());
		for (int32 i = 0; i < LeadingOnes; ++i)
		{
			OutBytes.Add(0);
		}
		for (int32 i = Bytes.Num() - 1; i >= 0; --i)
		{
			OutBytes.Add(Bytes[i]);
		}
		return true;
	}

	double Log2(double X)
	{
		return FMath::Loge(X) / FMath::Loge(2.0);
	}
}

FEightBitSynthParams UEightBitPresetLibrary::GeneratePreset(EEightBitPresetType PresetType, int32 Seed)
{
	using namespace EightBitPresetPrivate;

	FRandomStream Rng(Seed);
	FEightBitSynthParams P;
	P.Seed = Seed;

	auto FR = [&Rng](float Range) { return Frnd(Rng, Range); };
	auto RR = [&Rng](float From, float To) { return Rndr(Rng, From, To); };
	auto RI = [&Rng](int32 Max) { return Rnd(Rng, Max); };

	// Defaults mirror the reference generator's flat state
	P.EnvAttack = 0.0f;
	P.EnvSustain = 0.3f;
	P.EnvPunch = 0.0f;
	P.EnvDecay = 0.4f;
	P.BaseFreq = 0.3f;
	P.FreqLimit = 0.0f;
	P.FreqRamp = 0.0f;
	P.FreqDeltaRamp = 0.0f;
	P.VibStrength = 0.0f;
	P.VibSpeed = 0.0f;
	P.ArpMod = 0.0f;
	P.ArpSpeed = 0.0f;
	P.Duty = 0.0f;
	P.DutyRamp = 0.0f;
	P.RepeatSpeed = 0.0f;
	P.FlangerOffset = 0.0f;
	P.FlangerRamp = 0.0f;
	P.LpfFreq = 1.0f;
	P.LpfRamp = 0.0f;
	P.LpfResonance = 0.0f;
	P.HpfFreq = 0.0f;
	P.HpfRamp = 0.0f;
	P.SoundVolume = 0.5f;
	P.SampleRateMode = EEightBitSampleRateMode::Rate44100;
	P.BitDepth = EEightBitBitDepth::Bits8;

	switch (PresetType)
	{
	case EEightBitPresetType::PickupCoin:
		P.WaveShape = EEightBitWaveShape::Sawtooth;
		P.BaseFreq = 0.4f + FR(0.5f);
		P.EnvSustain = FR(0.1f);
		P.EnvDecay = 0.1f + FR(0.4f);
		P.EnvPunch = 0.3f + FR(0.3f);
		if (RI(1))
		{
			P.ArpSpeed = 0.5f + FR(0.2f);
			P.ArpMod = 0.2f + FR(0.4f);
		}
		break;

	case EEightBitPresetType::LaserShoot:
	{
		P.WaveShape = static_cast<EEightBitWaveShape>(RI(2));
		if (P.WaveShape == EEightBitWaveShape::Sine && RI(1))
		{
			P.WaveShape = static_cast<EEightBitWaveShape>(RI(1));
		}
		if (RI(2) == 0)
		{
			P.BaseFreq = 0.3f + FR(0.6f);
			P.FreqLimit = FR(0.1f);
			P.FreqRamp = -0.35f - FR(0.3f);
		}
		else
		{
			P.BaseFreq = 0.5f + FR(0.5f);
			P.FreqLimit = P.BaseFreq - 0.2f - FR(0.6f);
			if (P.FreqLimit < 0.2f)
			{
				P.FreqLimit = 0.2f;
			}
			P.FreqRamp = -0.15f - FR(0.2f);
		}
		if (P.WaveShape == EEightBitWaveShape::Sawtooth)
		{
			P.Duty = 1.0f;
		}
		if (RI(1))
		{
			P.Duty = FR(0.5f);
			P.DutyRamp = FR(0.2f);
		}
		else
		{
			P.Duty = 0.4f + FR(0.5f);
			P.DutyRamp = -FR(0.7f);
		}
		P.EnvSustain = 0.1f + FR(0.2f);
		P.EnvDecay = FR(0.4f);
		if (RI(1))
		{
			P.EnvPunch = FR(0.3f);
		}
		if (RI(2) == 0)
		{
			P.FlangerOffset = FR(0.2f);
			P.FlangerRamp = -FR(0.2f);
		}
		P.HpfFreq = FR(0.3f);
		break;
	}

	case EEightBitPresetType::Explosion:
		P.WaveShape = EEightBitWaveShape::Noise;
		if (RI(1))
		{
			P.BaseFreq = Sqr(0.1f + FR(0.4f));
			P.FreqRamp = -0.1f + FR(0.4f);
		}
		else
		{
			P.BaseFreq = Sqr(0.2f + FR(0.7f));
			P.FreqRamp = -0.2f - FR(0.2f);
		}
		if (RI(4) == 0)
		{
			P.FreqRamp = 0.0f;
		}
		if (RI(2) == 0)
		{
			P.RepeatSpeed = 0.3f + FR(0.5f);
		}
		P.EnvSustain = 0.1f + FR(0.3f);
		P.EnvDecay = FR(0.5f);
		if (RI(1))
		{
			P.FlangerOffset = -0.3f + FR(0.9f);
			P.FlangerRamp = -FR(0.3f);
		}
		P.EnvPunch = 0.2f + FR(0.6f);
		if (RI(1))
		{
			P.VibStrength = FR(0.7f);
			P.VibSpeed = FR(0.6f);
		}
		if (RI(2) == 0)
		{
			P.ArpSpeed = 0.6f + FR(0.3f);
			P.ArpMod = 0.8f - FR(1.6f);
		}
		break;

	case EEightBitPresetType::PowerUp:
		if (RI(1))
		{
			P.WaveShape = EEightBitWaveShape::Sawtooth;
			P.Duty = 1.0f;
		}
		else
		{
			P.WaveShape = EEightBitWaveShape::Square;
			P.Duty = FR(0.6f);
		}
		P.BaseFreq = 0.2f + FR(0.3f);
		if (RI(1))
		{
			P.FreqRamp = 0.1f + FR(0.4f);
			P.RepeatSpeed = 0.4f + FR(0.4f);
		}
		else
		{
			P.FreqRamp = 0.05f + FR(0.2f);
			if (RI(1))
			{
				P.VibStrength = FR(0.7f);
				P.VibSpeed = FR(0.6f);
			}
		}
		P.EnvSustain = FR(0.4f);
		P.EnvDecay = 0.1f + FR(0.4f);
		break;

	case EEightBitPresetType::HitHurt:
		P.WaveShape = static_cast<EEightBitWaveShape>(RI(2));
		if (P.WaveShape == EEightBitWaveShape::Sine)
		{
			P.WaveShape = EEightBitWaveShape::Noise;
		}
		if (P.WaveShape == EEightBitWaveShape::Square)
		{
			P.Duty = FR(0.6f);
		}
		if (P.WaveShape == EEightBitWaveShape::Sawtooth)
		{
			P.Duty = 1.0f;
		}
		P.BaseFreq = 0.2f + FR(0.6f);
		P.FreqRamp = -0.3f - FR(0.4f);
		P.EnvSustain = FR(0.1f);
		P.EnvDecay = 0.1f + FR(0.2f);
		if (RI(1))
		{
			P.HpfFreq = FR(0.3f);
		}
		break;

	case EEightBitPresetType::Jump:
		P.WaveShape = EEightBitWaveShape::Square;
		P.Duty = FR(0.6f);
		P.BaseFreq = 0.3f + FR(0.3f);
		P.FreqRamp = 0.1f + FR(0.2f);
		P.EnvSustain = 0.1f + FR(0.3f);
		P.EnvDecay = 0.1f + FR(0.2f);
		if (RI(1))
		{
			P.HpfFreq = FR(0.3f);
		}
		if (RI(1))
		{
			P.LpfFreq = 1.0f - FR(0.6f);
		}
		break;

	case EEightBitPresetType::Click:
	{
		const bool bBase = (RI(1) != 0);
		if (bBase)
		{
			P.WaveShape = EEightBitWaveShape::Noise;
			P.BaseFreq = Sqr(0.1f + FR(0.4f));
			P.FreqRamp = -0.1f + FR(0.4f);
			P.EnvSustain = 0.1f + FR(0.3f);
			P.EnvDecay = FR(0.5f);
			P.EnvPunch = 0.2f + FR(0.6f);
		}
		else
		{
			P.WaveShape = static_cast<EEightBitWaveShape>(RI(2));
			P.BaseFreq = 0.2f + FR(0.6f);
			P.FreqRamp = -0.3f - FR(0.4f);
			P.EnvSustain = FR(0.1f);
			P.EnvDecay = 0.1f + FR(0.2f);
		}
		if (RI(1))
		{
			P.FreqRamp = -0.5f + FR(1.0f);
		}
		if (RI(1))
		{
			P.EnvSustain = (FR(0.4f) + 0.2f) * P.EnvSustain;
			P.EnvDecay = (FR(0.4f) + 0.2f) * P.EnvDecay;
		}
		if (RI(3) == 0)
		{
			P.EnvAttack = FR(0.3f);
		}
		P.BaseFreq = 1.0f - FR(0.25f);
		P.HpfFreq = 1.0f - FR(0.1f);
		break;
	}

	case EEightBitPresetType::BlipSelect:
		P.WaveShape = static_cast<EEightBitWaveShape>(RI(1));
		P.Duty = (P.WaveShape == EEightBitWaveShape::Square) ? FR(0.6f) : 1.0f;
		P.BaseFreq = 0.2f + FR(0.4f);
		P.EnvSustain = 0.1f + FR(0.1f);
		P.EnvDecay = FR(0.2f);
		P.HpfFreq = 0.1f;
		break;

	case EEightBitPresetType::Synth:
	{
		P.WaveShape = static_cast<EEightBitWaveShape>(RI(1));
		const float Freqs[3] = { 0.2723171360931539f, 0.19255692561524382f, 0.13615778746815113f };
		P.BaseFreq = Freqs[FMath::Clamp(RI(2), 0, 2)];
		P.EnvAttack = (RI(4) > 3) ? FR(0.5f) : 0.0f;
		P.EnvSustain = FR(1.0f);
		P.EnvPunch = FR(1.0f);
		P.EnvDecay = FR(0.9f) + 0.1f;
		const float ArpMods[7] = { 0.0f, 0.0f, 0.0f, 0.0f, -0.3162f, 0.7454f, 0.7454f };
		P.ArpMod = ArpMods[FMath::Clamp(RI(6), 0, 6)];
		P.ArpSpeed = FR(0.5f) + 0.4f;
		P.Duty = FR(1.0f);
		P.DutyRamp = (RI(2) == 2) ? FR(1.0f) : 0.0f;
		P.LpfFreq = (RI(1) == 1) ? (0.9f * FR(1.0f) * FR(1.0f) + 0.1f) : 1.0f;
		P.LpfRamp = RR(-1.0f, 1.0f);
		P.LpfResonance = FR(1.0f);
		P.HpfFreq = (RI(3) == 3) ? FR(1.0f) : 0.0f;
		P.HpfRamp = (RI(3) == 3) ? FR(1.0f) : 0.0f;
		break;
	}

	case EEightBitPresetType::Tone:
		P.WaveShape = EEightBitWaveShape::Sine;
		P.BaseFreq = 0.35173364f;
		P.EnvSustain = 0.6641f;
		P.EnvDecay = 0.0f;
		P.EnvPunch = 0.0f;
		break;

	case EEightBitPresetType::Random:
	default:
	{
		P.WaveShape = static_cast<EEightBitWaveShape>(RI(3));
		if (RI(1))
		{
			P.BaseFreq = Cube(FR(2.0f) - 1.0f) + 0.5f;
		}
		else
		{
			P.BaseFreq = Sqr(FR(1.0f));
		}
		P.FreqLimit = 0.0f;
		P.FreqRamp = FMath::Pow(FR(2.0f) - 1.0f, 5.0f);
		if (P.BaseFreq > 0.7f && P.FreqRamp > 0.2f)
		{
			P.FreqRamp = -P.FreqRamp;
		}
		if (P.BaseFreq < 0.2f && P.FreqRamp < -0.05f)
		{
			P.FreqRamp = -P.FreqRamp;
		}
		P.FreqDeltaRamp = FMath::Pow(FR(2.0f) - 1.0f, 3.0f);
		P.Duty = FR(2.0f) - 1.0f;
		P.DutyRamp = FMath::Pow(FR(2.0f) - 1.0f, 3.0f);
		P.VibStrength = FMath::Pow(FR(2.0f) - 1.0f, 3.0f);
		P.VibSpeed = RR(-1.0f, 1.0f);
		P.EnvAttack = Cube(RR(-1.0f, 1.0f));
		P.EnvSustain = Sqr(RR(-1.0f, 1.0f));
		P.EnvDecay = RR(-1.0f, 1.0f);
		P.EnvPunch = FMath::Pow(FR(0.8f), 2.0f);
		if (P.EnvAttack + P.EnvSustain + P.EnvDecay < 0.2f)
		{
			P.EnvSustain += 0.2f + FR(0.3f);
			P.EnvDecay += 0.2f + FR(0.3f);
		}
		P.LpfResonance = RR(-1.0f, 1.0f);
		P.LpfFreq = 1.0f - FMath::Pow(FR(1.0f), 3.0f);
		P.LpfRamp = FMath::Pow(FR(2.0f) - 1.0f, 3.0f);
		if (P.LpfFreq < 0.1f && P.LpfRamp < -0.05f)
		{
			P.LpfRamp = -P.LpfRamp;
		}
		P.HpfFreq = FMath::Pow(FR(1.0f), 5.0f);
		P.HpfRamp = FMath::Pow(FR(2.0f) - 1.0f, 5.0f);
		P.FlangerOffset = FMath::Pow(FR(2.0f) - 1.0f, 3.0f);
		P.FlangerRamp = FMath::Pow(FR(2.0f) - 1.0f, 3.0f);
		P.RepeatSpeed = FR(2.0f) - 1.0f;
		P.ArpSpeed = FR(2.0f) - 1.0f;
		P.ArpMod = FR(2.0f) - 1.0f;
		break;
	}
	}

	P.ClampParameters();
	return P;
}

FEightBitSynthParams UEightBitPresetLibrary::Mutate(const FEightBitSynthParams& InParams, int32 Seed)
{
	FRandomStream Rng(Seed);
	FEightBitSynthParams P = InParams;
	P.Seed = Seed;

	auto MaybeNudge = [&Rng](float& Value)
	{
		if (Rnd(Rng, 1) != 0)
		{
			Value += Frnd(Rng, 0.1f) - 0.05f;
		}
	};

	MaybeNudge(P.BaseFreq);
	MaybeNudge(P.FreqRamp);
	MaybeNudge(P.FreqDeltaRamp);
	MaybeNudge(P.Duty);
	MaybeNudge(P.DutyRamp);
	MaybeNudge(P.VibStrength);
	MaybeNudge(P.VibSpeed);
	MaybeNudge(P.EnvAttack);
	MaybeNudge(P.EnvSustain);
	MaybeNudge(P.EnvDecay);
	MaybeNudge(P.EnvPunch);
	MaybeNudge(P.LpfResonance);
	MaybeNudge(P.LpfFreq);
	MaybeNudge(P.LpfRamp);
	MaybeNudge(P.HpfFreq);
	MaybeNudge(P.HpfRamp);
	MaybeNudge(P.FlangerOffset);
	MaybeNudge(P.FlangerRamp);
	MaybeNudge(P.RepeatSpeed);
	MaybeNudge(P.ArpSpeed);
	MaybeNudge(P.ArpMod);

	P.ClampParameters();
	return P;
}

FString UEightBitPresetLibrary::ToJsonString(const FEightBitSynthParams& InParams)
{
	TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
	Obj->SetBoolField(TEXT("oldParams"), true);
	Obj->SetNumberField(TEXT("wave_type"), static_cast<int32>(InParams.WaveShape));

	const float Values[] = {
		InParams.EnvAttack, InParams.EnvSustain, InParams.EnvPunch, InParams.EnvDecay,
		InParams.BaseFreq, InParams.FreqLimit, InParams.FreqRamp, InParams.FreqDeltaRamp,
		InParams.VibStrength, InParams.VibSpeed,
		InParams.ArpMod, InParams.ArpSpeed,
		InParams.Duty, InParams.DutyRamp, InParams.RepeatSpeed,
		InParams.FlangerOffset, InParams.FlangerRamp,
		InParams.LpfFreq, InParams.LpfRamp, InParams.LpfResonance,
		InParams.HpfFreq, InParams.HpfRamp,
		InParams.SoundVolume
	};

	const TArray<FName>& Order = EightBitPresetPrivate::GetJsonOrder();
	for (int32 i = 0; i < Order.Num(); ++i)
	{
		if (Order[i] == FName("wave_type"))
		{
			continue;
		}
		// Order skips wave_type at index 0; the remaining 22 map onto Values[0..21]
		const int32 ValueIdx = i - 1;
		if (ValueIdx >= 0 && ValueIdx < 22)
		{
			Obj->SetNumberField(Order[i].ToString(), Values[ValueIdx]);
		}
	}
	Obj->SetNumberField(TEXT("sound_vol"), InParams.SoundVolume);
	Obj->SetNumberField(TEXT("sample_rate"), FEightBitSynthParams::SampleRateModeToHz(InParams.SampleRateMode));
	Obj->SetNumberField(TEXT("sample_size"), FEightBitSynthParams::BitDepthToInt(InParams.BitDepth));
	Obj->SetNumberField(TEXT("seed"), InParams.Seed);

	FString Out;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Out);
	FJsonSerializer::Serialize(Obj, Writer);
	return Out;
}

bool UEightBitPresetLibrary::FromJsonString(const FString& JsonString, FEightBitSynthParams& OutParams)
{
	TSharedPtr<FJsonObject> Obj;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonString);
	if (!FJsonSerializer::Deserialize(Reader, Obj) || !Obj.IsValid())
	{
		return false;
	}

	FEightBitSynthParams P;
	if (Obj->HasField(TEXT("wave_type")))
	{
		P.WaveShape = static_cast<EEightBitWaveShape>(FMath::Clamp(static_cast<int32>(Obj->GetNumberField(TEXT("wave_type"))), 0, 3));
	}

	const TArray<FName>& Order = EightBitPresetPrivate::GetJsonOrder();
	float Values[22] = { 0 };
	for (int32 i = 1; i < Order.Num(); ++i)
	{
		double V = 0.0;
		if (Obj->TryGetNumberField(Order[i].ToString(), V))
		{
			Values[i - 1] = static_cast<float>(V);
		}
	}

	P.EnvAttack = Values[0];
	P.EnvSustain = Values[1];
	P.EnvPunch = Values[2];
	P.EnvDecay = Values[3];
	P.BaseFreq = Values[4];
	P.FreqLimit = Values[5];
	P.FreqRamp = Values[6];
	P.FreqDeltaRamp = Values[7];
	P.VibStrength = Values[8];
	P.VibSpeed = Values[9];
	P.ArpMod = Values[10];
	P.ArpSpeed = Values[11];
	P.Duty = Values[12];
	P.DutyRamp = Values[13];
	P.RepeatSpeed = Values[14];
	P.FlangerOffset = Values[15];
	P.FlangerRamp = Values[16];
	P.LpfFreq = Values[17];
	P.LpfRamp = Values[18];
	P.LpfResonance = Values[19];
	P.HpfFreq = Values[20];
	P.HpfRamp = Values[21];

	double D = 0.5;
	if (Obj->TryGetNumberField(TEXT("sound_vol"), D))
	{
		P.SoundVolume = static_cast<float>(D);
	}
	int32 Rate = 44100;
	if (Obj->TryGetNumberField(TEXT("sample_rate"), D))
	{
		Rate = FMath::RoundToInt(D);
	}
	P.SampleRateMode = FEightBitSynthParams::HzToSampleRateMode(Rate);

	int32 Bits = 8;
	if (Obj->TryGetNumberField(TEXT("sample_size"), D))
	{
		Bits = FMath::RoundToInt(D);
	}
	P.BitDepth = (Bits == 16) ? EEightBitBitDepth::Bits16 : EEightBitBitDepth::Bits8;

	if (Obj->TryGetNumberField(TEXT("seed"), D))
	{
		P.Seed = FMath::RoundToInt(D);
	}

	P.ClampParameters();
	OutParams = P;
	return true;
}

FString UEightBitPresetLibrary::ToBase58(const FEightBitSynthParams& InParams)
{
	TArray<uint8> Bytes;
	EightBitPresetPrivate::PackParams(InParams, Bytes);
	return EightBitPresetPrivate::Base58Encode(Bytes);
}

bool UEightBitPresetLibrary::DecodeBase58PayloadStrict(const FString& Code,TArray<uint8>& Bytes)
{
 Bytes.Reset();if(Code.IsEmpty()||Code.Len()>128||Code!=Code.TrimStartAndEnd())return false;
 if(!EightBitPresetPrivate::Base58Decode(Code,Bytes)||Bytes.Num()!=89){Bytes.Reset();return false;}return true;
}

bool UEightBitPresetLibrary::FromBase58(const FString& Code, FEightBitSynthParams& OutParams)
{
	TArray<uint8> Bytes;
	if (!EightBitPresetPrivate::Base58Decode(Code.TrimStartAndEnd(), Bytes))
	{
		return false;
	}
	return EightBitPresetPrivate::UnpackParams(Bytes, OutParams);
}

float UEightBitPresetLibrary::SliderToPhysical(FName ParameterName, float Value)
{
	using namespace EightBitPresetPrivate;
	const FString Name = ParameterName.ToString();

	if (Name == TEXT("p_env_attack"))  return Value * Value * 100000.0f / 44100.0f;
	if (Name == TEXT("p_env_sustain")) return Value * Value * 100000.0f / 44100.0f;
	if (Name == TEXT("p_env_decay"))   return Value * Value * 100000.0f / 44100.0f;
	if (Name == TEXT("p_env_punch"))   return Value * 100.0f;
	if (Name == TEXT("p_base_freq"))   return 8.0f * 44100.0f * (Value * Value + 0.001f) / 100.0f;
	if (Name == TEXT("p_freq_limit"))  return 8.0f * 44100.0f * (Value * Value + 0.001f) / 100.0f;
	if (Name == TEXT("p_freq_ramp"))
	{
		const double Mult = 1.0 - static_cast<double>(Cube(Value)) * 0.01;
		return static_cast<float>(44100.0 * Log2(Mult));
	}
	if (Name == TEXT("p_freq_dramp"))
	{
		const double Slide = -static_cast<double>(Cube(Value)) * 0.000001;
		return static_cast<float>(Slide * 44100.0 / FMath::Pow(2.0, -44101.0 / 44100.0));
	}
	if (Name == TEXT("p_vib_speed"))    return (441000.0f / 64.0f) * (Value * Value * 0.01f);
	if (Name == TEXT("p_vib_strength")) return Value * 100.0f;
	if (Name == TEXT("p_arp_mod"))
	{
		const float Mult = (Value >= 0.0f) ? (1.0f - Value * Value * 0.9f) : (1.0f + Value * Value * 10.0f);
		return (FMath::IsNearlyZero(Mult)) ? 0.0f : 1.0f / Mult;
	}
	if (Name == TEXT("p_arp_speed"))
	{
		if (FMath::IsNearlyEqual(Value, 1.0f))
		{
			return 0.0f;
		}
		const float T = FMath::FloorToFloat((1.0f - Value) * (1.0f - Value) * 20000.0f + 32.0f);
		return T / 44100.0f;
	}
	if (Name == TEXT("p_duty"))      return 100.0f * (0.5f - Value * 0.5f);
	if (Name == TEXT("p_duty_ramp")) return 8.0f * 44100.0f * (-Value * 0.00005f);
	if (Name == TEXT("p_repeat_speed"))
	{
		if (FMath::IsNearlyZero(Value))
		{
			return 0.0f;
		}
		const float T = FMath::FloorToFloat((1.0f - Value) * (1.0f - Value) * 20000.0f + 32.0f);
		return (T > 0.0f) ? (44100.0f / T) : 0.0f;
	}
	if (Name == TEXT("p_pha_offset"))
	{
		const float Offset = Value * Value * 1020.0f;
		return 1000.0f * Offset / 44100.0f;
	}
	if (Name == TEXT("p_pha_ramp")) return 1000.0f * (Value * Value);
	if (Name == TEXT("p_lpf_freq"))
	{
		const float W = Cube(Value) * 0.1f;
		return (FMath::IsNearlyEqual(W, 0.1f)) ? 0.0f : (8.0f * 44100.0f * W / (1.0f - W));
	}
	if (Name == TEXT("p_lpf_ramp")) return FMath::Pow(1.0f + Value * 0.0001f, 44100.0f);
	if (Name == TEXT("p_lpf_resonance"))
	{
		const float Damping = 5.0f / (1.0f + Value * Value * 20.0f);
		return 100.0f * (1.0f - Damping * 0.11f) / 100.0f;
	}
	if (Name == TEXT("p_hpf_freq"))
	{
		const float W = Value * Value * 0.1f;
		return (FMath::IsNearlyZero(W)) ? 0.0f : (8.0f * 44100.0f * W / (1.0f - W));
	}
	if (Name == TEXT("p_hpf_ramp")) return FMath::Pow(1.0f + Value * 0.0003f, 44100.0f);
	if (Name == TEXT("sound_vol"))
	{
		const float G = FMath::Exp(Value) - 1.0f;
		return (G > 0.0f) ? (10.0f * FMath::LogX(10.0f, G * G)) : -96.0f;
	}
	return Value;
}

FString UEightBitPresetLibrary::GetParameterUnitSuffix(FName ParameterName)
{
	const FString Name = ParameterName.ToString();
	if (Name.StartsWith(TEXT("p_env_"))) return (Name == TEXT("p_env_punch")) ? TEXT("%") : TEXT("sec");
	if (Name == TEXT("p_base_freq") || Name == TEXT("p_freq_limit")) return TEXT("Hz");
	if (Name == TEXT("p_freq_ramp")) return TEXT("8va/sec");
	if (Name == TEXT("p_freq_dramp")) return TEXT("8va/s^2");
	if (Name == TEXT("p_vib_speed")) return TEXT("Hz");
	if (Name == TEXT("p_vib_strength")) return TEXT("%");
	if (Name == TEXT("p_arp_mod")) return TEXT("x");
	if (Name == TEXT("p_arp_speed")) return TEXT("sec");
	if (Name == TEXT("p_duty")) return TEXT("%");
	if (Name == TEXT("p_duty_ramp")) return TEXT("%/sec");
	if (Name == TEXT("p_repeat_speed")) return TEXT("Hz");
	if (Name == TEXT("p_pha_offset")) return TEXT("msec");
	if (Name == TEXT("p_pha_ramp")) return TEXT("msec/sec");
	if (Name == TEXT("p_lpf_freq") || Name == TEXT("p_hpf_freq")) return TEXT("Hz");
	if (Name == TEXT("p_lpf_resonance")) return TEXT("%");
	if (Name == TEXT("p_lpf_ramp") || Name == TEXT("p_hpf_ramp")) return TEXT("^sec");
	if (Name == TEXT("sound_vol")) return TEXT("dB");
	return FString();
}

FString UEightBitPresetLibrary::FormatParameterValue(FName ParameterName, float Value)
{
	const FString Name = ParameterName.ToString();

	// OFF conditions mirroring the reference generator's units table
	if (Name == TEXT("p_vib_speed") && FMath::IsNearlyZero(Value)) return TEXT("OFF");
	if (Name == TEXT("p_vib_strength") && FMath::IsNearlyZero(Value)) return TEXT("OFF");
	if (Name == TEXT("p_arp_speed") && FMath::IsNearlyZero(Value)) return TEXT("OFF");
	if (Name == TEXT("p_arp_mod") && FMath::IsNearlyEqual(Value, 1.0f)) return TEXT("OFF");
	if (Name == TEXT("p_repeat_speed") && FMath::IsNearlyZero(Value)) return TEXT("OFF");
	if (Name == TEXT("p_pha_offset") && FMath::IsNearlyZero(Value)) return TEXT("OFF");
	if (Name == TEXT("p_pha_ramp") && FMath::IsNearlyZero(Value)) return TEXT("OFF");
	if (Name == TEXT("p_lpf_freq") && FMath::IsNearlyEqual(Value, 1.0f)) return TEXT("OFF");
	if (Name == TEXT("p_lpf_ramp") && FMath::IsNearlyEqual(Value, 1.0f)) return TEXT("OFF");
	if (Name == TEXT("p_hpf_freq") && FMath::IsNearlyZero(Value)) return TEXT("OFF");
	if (Name == TEXT("p_hpf_ramp") && FMath::IsNearlyEqual(Value, 1.0f)) return TEXT("OFF");

	const float Physical = SliderToPhysical(ParameterName, Value);
	const FString Suffix = GetParameterUnitSuffix(ParameterName);

	if (Name == TEXT("p_env_punch"))
	{
		return FString::Printf(TEXT("+%.4g%%"), Physical);
	}
	if (Name == TEXT("p_lpf_resonance"))
	{
		return FString::Printf(TEXT("%.4g%%"), Physical * 100.0f);
	}
	if (Name == TEXT("p_arp_mod"))
	{
		return FString::Printf(TEXT("x %.4g"), 1.0f / Physical);
	}
	if (Name == TEXT("sound_vol"))
	{
		return FString::Printf(TEXT("%+.4g dB"), Physical);
	}
	if (Suffix == TEXT("Hz"))
	{
		return FString::Printf(TEXT("%.0f Hz"), Physical);
	}
	if (Suffix == TEXT("sec"))
	{
		return FString::Printf(TEXT("%.6f sec"), Physical);
	}
	if (Suffix == TEXT("%"))
	{
		return FString::Printf(TEXT("%.4g%%"), Physical);
	}
	if (Suffix == TEXT("%/sec"))
	{
		return FString::Printf(TEXT("%.4g%%/sec"), Physical);
	}
	if (Suffix == TEXT("msec"))
	{
		return FString::Printf(TEXT("%.4g msec"), Physical);
	}
	if (Suffix == TEXT("msec/sec"))
	{
		return FString::Printf(TEXT("%.4g msec/sec"), Physical);
	}
	if (Suffix == TEXT("8va/sec"))
	{
		return FString::Printf(TEXT("%.4g 8va/sec"), Physical);
	}
	if (Suffix == TEXT("8va/s^2"))
	{
		return FString::Printf(TEXT("%.3e 8va/s^2"), Physical);
	}
	if (Suffix == TEXT("^sec"))
	{
		return FString::Printf(TEXT("%.4g ^sec"), Physical);
	}
	return FString::Printf(TEXT("%.4g"), Physical);
}
