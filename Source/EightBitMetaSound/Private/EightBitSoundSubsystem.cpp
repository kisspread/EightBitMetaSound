#include "EightBitSoundSubsystem.h"

#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "MetasoundBuilderBase.h"
#include "MetasoundBuilderSubsystem.h"
#include "MetasoundSource.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

#if WITH_EDITOR
#include "Editor.h"
#include "MetasoundEditorSubsystem.h"
#endif

#include "EightBitMetaSoundModule.h"
#include "EightBitPresetLibrary.h"
#include "EightBitSynthDSP.h"
#include "EightBitWaveExporter.h"

DEFINE_LOG_CATEGORY_STATIC(LogEightBitSoundSubsystem, Log, All);

namespace EightBitSubsystemPrivate
{
	const TCHAR* AssetDirectory = TEXT("/EightBitMetaSound/MetaSounds");
	const TCHAR* AssetName = TEXT("MS_EightBitSynth");
	const TCHAR* AssetPackagePath = TEXT("/EightBitMetaSound/MetaSounds/MS_EightBitSynth");
	const TCHAR* VoiceNamespace = TEXT("EightBitMetaSound");
	const TCHAR* VoiceNodeName = TEXT("Voice");

	struct FFloatPinDef
	{
		const TCHAR* Name;
		float Default;
	};

	// Order must match GetVoiceParameterPinNames() and FEightBitSynthParams
	const FFloatPinDef FloatPins[] = {
		{ TEXT("Attack"), 0.0f },
		{ TEXT("Sustain"), 0.3f },
		{ TEXT("Sustain Punch"), 0.0f },
		{ TEXT("Decay"), 0.4f },
		{ TEXT("Start Frequency"), 0.3f },
		{ TEXT("Min Frequency"), 0.0f },
		{ TEXT("Slide"), 0.0f },
		{ TEXT("Delta Slide"), 0.0f },
		{ TEXT("Vibrato Depth"), 0.0f },
		{ TEXT("Vibrato Speed"), 0.0f },
		{ TEXT("Arpeggio Mod"), 0.0f },
		{ TEXT("Arpeggio Speed"), 0.0f },
		{ TEXT("Duty Cycle"), 0.0f },
		{ TEXT("Duty Sweep"), 0.0f },
		{ TEXT("Retrigger Rate"), 0.0f },
		{ TEXT("Flanger Offset"), 0.0f },
		{ TEXT("Flanger Sweep"), 0.0f },
		{ TEXT("Low Pass Cutoff"), 1.0f },
		{ TEXT("Low Pass Sweep"), 0.0f },
		{ TEXT("Low Pass Resonance"), 0.0f },
		{ TEXT("High Pass Cutoff"), 0.0f },
		{ TEXT("High Pass Sweep"), 0.0f },
		{ TEXT("Volume"), 0.5f }
	};

	const TCHAR* IntPinNames[] = { TEXT("Wave Shape"), TEXT("Seed"), TEXT("Sample Rate Mode"), TEXT("Bit Depth") };
	const int32 IntPinDefaults[] = { 0, 1337, 0, 8 };
	const TCHAR* BoolPinName = TEXT("Format Crush");

	UWorld* ResolveAudioWorld()
	{
#if WITH_EDITOR
		if (GEditor)
		{
			if (UWorld* PIE = GEditor->GetPIEWorldContext() ? GEditor->GetPIEWorldContext()->World() : nullptr)
			{
				return PIE;
			}
			if (UWorld* EditorWorld = GEditor->GetEditorWorldContext().World())
			{
				return EditorWorld;
			}
		}
#endif
		if (GEngine)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.World() && (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE))
				{
					return Context.World();
				}
			}
		}
		return nullptr;
	}

	bool Failed(const TCHAR* Where, const EMetaSoundBuilderResult Result)
	{
		if (Result != EMetaSoundBuilderResult::Succeeded)
		{
			UE_LOG(LogEightBitSoundSubsystem, Warning, TEXT("%s failed (result=%d)"), Where, static_cast<int32>(Result));
			return true;
		}
		return false;
	}
}

FEightBitRenderResult UEightBitSoundSubsystem::RenderParams(const FEightBitSynthParams& InParams)
{
	FEightBitRenderResult Result;
	TArray<float> Samples;
	int32 Clipped = 0;
	FEightBitSynthDSP::RenderOffline(InParams, Samples, Clipped);

	Result.SampleRateHz = FEightBitSynthParams::SampleRateModeToHz(InParams.SampleRateMode);
	Result.BitDepth = FEightBitSynthParams::BitDepthToInt(InParams.BitDepth);
	Result.NumSamples = Samples.Num();
	Result.NumClipped = Clipped;
	Result.DurationSeconds = (Result.SampleRateHz > 0) ? (static_cast<float>(Result.NumSamples) / static_cast<float>(Result.SampleRateHz)) : 0.0f;
	Result.FileSizeBytes = Result.NumSamples * (Result.BitDepth / 8) + 44;
	FEightBitWaveExporter::ComputeWaveformPeaks(Samples, 256, Result.WaveformPeaks);
	FEightBitWaveExporter::ComputeWaveformSamples(Samples, 512, Result.WaveformSamples);
	return Result;
}

FEightBitRenderResult UEightBitSoundSubsystem::RenderPreset(EEightBitPresetType PresetType, int32 Seed)
{
	return RenderParams(UEightBitPresetLibrary::GeneratePreset(PresetType, Seed));
}

bool UEightBitSoundSubsystem::ExportWav(const FEightBitSynthParams& InParams, const FString& AbsoluteFilePath, FEightBitRenderResult& OutResult)
{
	const FString Directory = FPaths::GetPath(AbsoluteFilePath);
	if (!Directory.IsEmpty())
	{
		IFileManager::Get().MakeDirectory(*Directory, true);
	}
	return FEightBitWaveExporter::ExportWav(InParams, AbsoluteFilePath, OutResult);
}

bool UEightBitSoundSubsystem::ExportRawFloat32(const FEightBitSynthParams& InParams, const FString& AbsoluteFilePath, FEightBitRenderResult& OutResult)
{
	const FString Directory = FPaths::GetPath(AbsoluteFilePath);
	if (!Directory.IsEmpty())
	{
		IFileManager::Get().MakeDirectory(*Directory, true);
	}
	return FEightBitWaveExporter::ExportRawFloat32(InParams, AbsoluteFilePath, OutResult);
}

FString UEightBitSoundSubsystem::GetScratchDirectory() const
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("EightBitSoundLab"));
}

TArray<FName> UEightBitSoundSubsystem::GetVoiceParameterPinNames() const
{
	TArray<FName> Names;
	for (const EightBitSubsystemPrivate::FFloatPinDef& Pin : EightBitSubsystemPrivate::FloatPins)
	{
		Names.Add(FName(Pin.Name));
	}
	for (const TCHAR* IntPin : EightBitSubsystemPrivate::IntPinNames)
	{
		Names.Add(FName(IntPin));
	}
	Names.Add(FName(EightBitSubsystemPrivate::BoolPinName));
	return Names;
}

UMetaSoundSource* UEightBitSoundSubsystem::EnsureSynthSourceAsset()
{
	using namespace EightBitSubsystemPrivate;

	if (CachedSource)
	{
		return CachedSource;
	}

	if (UMetaSoundSource* Loaded = LoadObject<UMetaSoundSource>(nullptr, *FString::Printf(TEXT("%s.%s"), AssetPackagePath, AssetName)))
	{
		CachedSource = Loaded;
		return CachedSource;
	}

#if WITH_EDITOR
	UMetaSoundEditorSubsystem* EditorSubsystem = GEditor ? GEditor->GetEditorSubsystem<UMetaSoundEditorSubsystem>() : nullptr;
	UMetaSoundBuilderSubsystem* BuilderSubsystem = UMetaSoundBuilderSubsystem::Get();
	if (!EditorSubsystem || !BuilderSubsystem)
	{
		UE_LOG(LogEightBitSoundSubsystem, Error, TEXT("MetaSound builder/editor subsystem unavailable; cannot create %s."), AssetName);
		return nullptr;
	}

	EMetaSoundBuilderResult BuildResult = EMetaSoundBuilderResult::Failed;
	FMetaSoundBuilderNodeOutputHandle OnPlayOutput;
	FMetaSoundBuilderNodeInputHandle OnFinishedInput;
	TArray<FMetaSoundBuilderNodeInputHandle> AudioOutInputs;

	UMetaSoundSourceBuilder* Builder = BuilderSubsystem->CreateSourceBuilder(
		FName(TEXT("EightBitSynthBuilder")),
		OnPlayOutput,
		OnFinishedInput,
		AudioOutInputs,
		BuildResult,
		EMetaSoundOutputAudioFormat::Mono,
		/*bIsOneShot*/ true);

	if (!Builder || Failed(TEXT("CreateSourceBuilder"), BuildResult) || AudioOutInputs.Num() == 0)
	{
		return nullptr;
	}

	const FMetasoundFrontendClassName VoiceClassName{ FName(VoiceNamespace), FName(VoiceNodeName) };
	FMetaSoundNodeHandle VoiceNode = Builder->AddNodeByClassName(VoiceClassName, BuildResult, 1);
	if (Failed(TEXT("AddNodeByClassName(Voice)"), BuildResult) || !Builder->ContainsNode(VoiceNode))
	{
		return nullptr;
	}

	// Wire graph OnPlay -> node Play, node On Finished -> graph OnFinished, node audio -> graph audio out
	FMetaSoundBuilderNodeInputHandle PlayInput = Builder->FindNodeInputByName(VoiceNode, FName(TEXT("Play")), BuildResult);
	if (!Failed(TEXT("FindNodeInput(Play)"), BuildResult))
	{
		Builder->ConnectNodes(OnPlayOutput, PlayInput, BuildResult);
		Failed(TEXT("ConnectNodes(OnPlay->Play)"), BuildResult);
	}

	FMetaSoundBuilderNodeOutputHandle FinishedOutput = Builder->FindNodeOutputByName(VoiceNode, FName(TEXT("On Finished")), BuildResult);
	if (!Failed(TEXT("FindNodeOutput(On Finished)"), BuildResult))
	{
		Builder->ConnectNodes(FinishedOutput, OnFinishedInput, BuildResult);
		Failed(TEXT("ConnectNodes(OnFinished->OnFinished)"), BuildResult);
	}

	FMetaSoundBuilderNodeOutputHandle AudioOutput = Builder->FindNodeOutputByName(VoiceNode, FName(TEXT("Out Audio")), BuildResult);
	if (!Failed(TEXT("FindNodeOutput(Out Audio)"), BuildResult))
	{
		Builder->ConnectNodes(AudioOutput, AudioOutInputs[0], BuildResult);
		Failed(TEXT("ConnectNodes(Audio->GraphOut)"), BuildResult);
	}

	// Expose every voice parameter as a graph input bound to the corresponding node pin
	FName FloatTypeName;
	for (const FFloatPinDef& Pin : FloatPins)
	{
		FMetasoundFrontendLiteral Literal = BuilderSubsystem->CreateFloatMetaSoundLiteral(Pin.Default, FloatTypeName);
		FMetaSoundBuilderNodeOutputHandle InputOutput = Builder->AddGraphInputNode(FName(Pin.Name), FloatTypeName, Literal, BuildResult);
		if (Failed(TEXT("AddGraphInputNode(float)"), BuildResult))
		{
			continue;
		}
		FMetaSoundBuilderNodeInputHandle NodeInput = Builder->FindNodeInputByName(VoiceNode, FName(Pin.Name), BuildResult);
		if (!Failed(TEXT("FindNodeInput(float pin)"), BuildResult))
		{
			Builder->ConnectNodes(InputOutput, NodeInput, BuildResult);
			Failed(TEXT("ConnectNodes(float graph input)"), BuildResult);
		}
	}

	FName IntTypeName;
	for (int32 i = 0; i < UE_ARRAY_COUNT(IntPinNames); ++i)
	{
		FMetasoundFrontendLiteral Literal = BuilderSubsystem->CreateIntMetaSoundLiteral(IntPinDefaults[i], IntTypeName);
		FMetaSoundBuilderNodeOutputHandle InputOutput = Builder->AddGraphInputNode(FName(IntPinNames[i]), IntTypeName, Literal, BuildResult);
		if (Failed(TEXT("AddGraphInputNode(int)"), BuildResult))
		{
			continue;
		}
		FMetaSoundBuilderNodeInputHandle NodeInput = Builder->FindNodeInputByName(VoiceNode, FName(IntPinNames[i]), BuildResult);
		if (!Failed(TEXT("FindNodeInput(int pin)"), BuildResult))
		{
			Builder->ConnectNodes(InputOutput, NodeInput, BuildResult);
			Failed(TEXT("ConnectNodes(int graph input)"), BuildResult);
		}
	}

	FName BoolTypeName;
	{
		FMetasoundFrontendLiteral Literal = BuilderSubsystem->CreateBoolMetaSoundLiteral(true, BoolTypeName);
		FMetaSoundBuilderNodeOutputHandle InputOutput = Builder->AddGraphInputNode(FName(BoolPinName), BoolTypeName, Literal, BuildResult);
		if (!Failed(TEXT("AddGraphInputNode(bool)"), BuildResult))
		{
			FMetaSoundBuilderNodeInputHandle NodeInput = Builder->FindNodeInputByName(VoiceNode, FName(BoolPinName), BuildResult);
			if (!Failed(TEXT("FindNodeInput(bool pin)"), BuildResult))
			{
				Builder->ConnectNodes(InputOutput, NodeInput, BuildResult);
				Failed(TEXT("ConnectNodes(bool graph input)"), BuildResult);
			}
		}
	}

	TScriptInterface<IMetaSoundDocumentInterface> BuiltDocument = EditorSubsystem->BuildToAsset(
		Builder,
		TEXT("EightBitMetaSound"),
		AssetName,
		AssetDirectory,
		BuildResult);

	if (Failed(TEXT("BuildToAsset"), BuildResult))
	{
		return nullptr;
	}

	CachedSource = Cast<UMetaSoundSource>(BuiltDocument.GetObject());
	if (CachedSource)
	{
		UE_LOG(LogEightBitSoundSubsystem, Log, TEXT("Created MetaSound Source asset %s/%s."), AssetDirectory, AssetName);
	}
	return CachedSource;
#else
	UE_LOG(LogEightBitSoundSubsystem, Warning, TEXT("MS_EightBitSynth asset is missing and cannot be generated outside the editor."));
	return nullptr;
#endif
}

void UEightBitSoundSubsystem::ApplyParamsToComponent(UAudioComponent* Component, const FEightBitSynthParams& InParams)
{
	if (!Component)
	{
		return;
	}

	using namespace EightBitSubsystemPrivate;

	TArray<FAudioParameter> Params;
	Params.Reserve(UE_ARRAY_COUNT(FloatPins) + 5);

	const float Values[] = {
		InParams.EnvAttack, InParams.EnvSustain, InParams.EnvPunch, InParams.EnvDecay,
		InParams.BaseFreq, InParams.FreqLimit, InParams.FreqRamp, InParams.FreqDeltaRamp,
		InParams.VibStrength, InParams.VibSpeed,
		InParams.ArpMod, InParams.ArpSpeed,
		InParams.Duty, InParams.DutyRamp,
		InParams.RepeatSpeed,
		InParams.FlangerOffset, InParams.FlangerRamp,
		InParams.LpfFreq, InParams.LpfRamp, InParams.LpfResonance,
		InParams.HpfFreq, InParams.HpfRamp,
		InParams.SoundVolume
	};

	for (int32 i = 0; i < UE_ARRAY_COUNT(FloatPins); ++i)
	{
		Params.Emplace(FName(FloatPins[i].Name), Values[i]);
	}

	Params.Emplace(FName(IntPinNames[0]), static_cast<int32>(InParams.WaveShape));
	Params.Emplace(FName(IntPinNames[1]), InParams.Seed);
	Params.Emplace(FName(IntPinNames[2]), static_cast<int32>(InParams.SampleRateMode));
	Params.Emplace(FName(IntPinNames[3]), FEightBitSynthParams::BitDepthToInt(InParams.BitDepth));
	Params.Emplace(FName(BoolPinName), true);

	Component->SetParameters_Blueprint(Params);
}

UAudioComponent* UEightBitSoundSubsystem::PlayParams(const FEightBitSynthParams& InParams)
{
	UMetaSoundSource* Source = EnsureSynthSourceAsset();
	if (!Source)
	{
		UE_LOG(LogEightBitSoundSubsystem, Error, TEXT("PlayParams: no MetaSound Source available."));
		return nullptr;
	}

	UWorld* World = EightBitSubsystemPrivate::ResolveAudioWorld();
	if (!World)
	{
		UE_LOG(LogEightBitSoundSubsystem, Error, TEXT("PlayParams: no world available for playback."));
		return nullptr;
	}

	StopPreview();

	// Create without starting: all instance defaults must be present before the
	// first generator is initialized. SpawnSound2D already plays and caused a
	// default-parameter first start followed by the explicit Play below.
	UAudioComponent* Component = UGameplayStatics::CreateSound2D(World, Source, 1.0f, 1.0f, 0.0f, nullptr, false, true);
	if (!Component)
	{
		return nullptr;
	}

	ApplyParamsToComponent(Component, InParams);
	Component->Play();
	PreviewComponent = Component;
	return Component;
}

void UEightBitSoundSubsystem::StopPreview()
{
	if (PreviewComponent)
	{
		PreviewComponent->Stop();
		PreviewComponent->DestroyComponent();
		PreviewComponent = nullptr;
	}
}

void UEightBitSoundSubsystem::TriggerPlay(UAudioComponent* Component)
{
	if (Component)
	{
		Component->SetTriggerParameter(FName(TEXT("Play")));
	}
}
