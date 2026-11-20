#pragma once

#include "CoreMinimal.h"
#include "EightBitSynthTypes.h"
#include "Subsystems/EngineSubsystem.h"
#include "EightBitSoundSubsystem.generated.h"

class UAudioComponent;
class UMetaSoundSource;
class USoundAttenuation;

/**
 * Blueprint/Python facing facade for the 8-bit procedural synthesizer:
 * preset access, offline rendering, WAV export and MetaSound Source playback.
 */
UCLASS()
class EIGHTBITMETASOUND_API UEightBitSoundSubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	/** Render the given parameters offline and return sample/clip statistics plus waveform peaks. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	FEightBitRenderResult RenderParams(const FEightBitSynthParams& InParams);

	/** Generate a preset and render it offline. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	FEightBitRenderResult RenderPreset(EEightBitPresetType PresetType, int32 Seed = 1337);

	/** Export the given parameters to a RIFF/WAVE file (8-bit or 16-bit PCM depending on the params). */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	bool ExportWav(const FEightBitSynthParams& InParams, const FString& AbsoluteFilePath, FEightBitRenderResult& OutResult);

	/** Export little-endian float32 samples for numeric verification (writes .raw next to the given path). */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	bool ExportRawFloat32(const FEightBitSynthParams& InParams, const FString& AbsoluteFilePath, FEightBitRenderResult& OutResult);

	/** Absolute path to the engine's Saved directory for scratch output. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	FString GetScratchDirectory() const;

	/** Create (or reuse) the bundled 8-bit MetaSound Source asset that instantiates the voice node. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	UMetaSoundSource* EnsureSynthSourceAsset();

	/**
	 * Play the given parameters immediately using the bundled MetaSound Source asset.
	 * Returns the spawned audio component (owner is the transient package; the component self-destructs on finish).
	 */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	UAudioComponent* PlayParams(const FEightBitSynthParams& InParams);

	/** Stop any component started by PlayParams. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	void StopPreview();

	/** Class name parts of the custom voice node, for graph-building code. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	FName GetVoiceNodeNamespace() const { return FName(TEXT("EightBitMetaSound")); }

	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	FName GetVoiceNodeName() const { return FName(TEXT("Voice")); }

	/** Names of the voice node's parameter pins, in canonical order. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	TArray<FName> GetVoiceParameterPinNames() const;

	/** Push a full parameter set onto a playing/prepared audio component via the MetaSound parameter interface. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	void ApplyParamsToComponent(UAudioComponent* Component, const FEightBitSynthParams& InParams);

	/** Trigger the "Play" pin on a component built from the bundled source asset. */
	UFUNCTION(BlueprintCallable, Category = "8BitSynth")
	void TriggerPlay(UAudioComponent* Component);

private:
	UPROPERTY(Transient)
	TObjectPtr<UMetaSoundSource> CachedSource;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> PreviewComponent;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> PreviewAttenuation;
};
