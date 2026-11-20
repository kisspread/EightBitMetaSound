#pragma once

#include "CoreMinimal.h"
#include "EightBitSynthTypes.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"

class SLeafWidget;
class SEightBitWaveform;
class SEditableTextBox;
class UAudioComponent;

/**
 * Interactive 8-bit sound generator workbench:
 * left = preset generator, middle = manual parameter sliders, right = output/sound panel.
 */
class SEightBitSynthWorkbench : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEightBitSynthWorkbench) {}
		SLATE_ARGUMENT(TWeakPtr<SDockTab>, ParentTab)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	struct FParamRowDef
	{
		const TCHAR* Label;
		float FEightBitSynthParams::* Member;
		float Min;
		float Max;
		FName UnitKey;
	};

	static const TArray<FParamRowDef>& GetParamRows();

	TSharedRef<SWidget> MakeHeader(const FText& Text);
	TSharedRef<SWidget> MakeParamRow(const FParamRowDef& Row);
	TSharedRef<SWidget> MakePresetButton(const FText& Label, EEightBitPresetType Type);
	TSharedRef<SWidget> MakeWaveButton(const FText& Label, EEightBitWaveShape Shape);
	TSharedRef<SWidget> MakeRateButton(const FText& Label, EEightBitSampleRateMode Mode);
	TSharedRef<SWidget> MakeBitDepthButton(const FText& Label, EEightBitBitDepth Depth);

	void GenerateFromPreset(EEightBitPresetType Type);
	void MutateCurrent();
	void PlayCurrent();
	void StopPlayback();
	void ExportWav();
	void SaveJson();
	void LoadJson();
	void RefreshPreview();
	void UpdateShareCode();

	FText GetStatsText() const;
	FText GetGainText() const;
	FText GetShareCodeText() const;
	FText GetExportStatusText() const;
	FSlateColor GetWaveButtonColor(EEightBitWaveShape Shape) const;
	FSlateColor GetRateButtonColor(EEightBitSampleRateMode Mode) const;
	FSlateColor GetBitDepthButtonColor(EEightBitBitDepth Depth) const;

	FEightBitSynthParams Params;
	FRandomStream RandomStream;

	TSharedPtr<SEightBitWaveform> WaveformWidget;
	TSharedPtr<SEditableTextBox> ShareCodeBox;

	// Cached statistics
	int32 CachedNumSamples = 0;
	int32 CachedClipped = 0;
	int32 CachedFileSize = 0;
	float CachedDuration = 0.0f;
	FString ExportStatus;
	FString LastWavPath;

	TWeakObjectPtr<UAudioComponent> ActiveComponent;
	TWeakPtr<SDockTab> ParentTab;
};
