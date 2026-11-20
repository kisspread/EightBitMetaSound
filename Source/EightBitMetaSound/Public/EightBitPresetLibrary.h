#pragma once

#include "CoreMinimal.h"
#include "EightBitSynthTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EightBitPresetLibrary.generated.h"

/**
 * Preset generation, mutation, serialization and human-readable unit formatting
 * for the 8-bit procedural synthesizer.
 */
UCLASS()
class EIGHTBITMETASOUND_API UEightBitPresetLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Generate one of the built-in game SFX presets (or a fully random one). */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth|Presets")
	static FEightBitSynthParams GeneratePreset(EEightBitPresetType PresetType, int32 Seed = 1337);

	/** Randomly mutate a parameter set (small deltas on a random subset of sliders). */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth|Presets")
	static FEightBitSynthParams Mutate(const FEightBitSynthParams& InParams, int32 Seed = 1337);

	/** Serialize parameters to a jsfxr-style JSON object string. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth|Serialization")
	static FString ToJsonString(const FEightBitSynthParams& InParams);

	/** Parse parameters from a jsfxr-style JSON object string. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth|Serialization")
	static bool FromJsonString(const FString& JsonString, FEightBitSynthParams& OutParams);

	/** Encode parameters into a compact Base58 share code. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth|Serialization")
	static FString ToBase58(const FEightBitSynthParams& InParams);

	/** Migration-only raw decoder: <=128 characters, exactly89 bytes; no clamp. */
	static bool DecodeBase58PayloadStrict(const FString& Code,TArray<uint8>& Bytes);
	/** Decode a Base58 share code produced by ToBase58. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth|Serialization")
	static bool FromBase58(const FString& Code, FEightBitSynthParams& OutParams);

	/**
	 * Format a normalized slider value into its physical unit text
	 * (Hz, sec, 8va/sec, %, dB, msec, OFF), mirroring the reference generator's readouts.
	 */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth|Display")
	static FString FormatParameterValue(FName ParameterName, float Value);

	/** Physical unit suffix for a parameter name (e.g. "Hz", "sec", "%"). */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth|Display")
	static FString GetParameterUnitSuffix(FName ParameterName);

	/** Convert a normalized slider value to its physical value. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth|Display")
	static float SliderToPhysical(FName ParameterName, float Value);

	// -- helpers used by the node/UI layer --
	static float Frnd(FRandomStream& Rng, float Range) { return Rng.FRand() * Range; }
	static float Rndr(FRandomStream& Rng, float From, float To) { return Rng.FRand() * (To - From) + From; }
	static int32 Rnd(FRandomStream& Rng, int32 Max) { return FMath::FloorToInt32(Rng.FRand() * static_cast<float>(Max + 1)); }
};
