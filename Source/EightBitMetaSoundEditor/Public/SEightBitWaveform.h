#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"

/** Waveform preview: draws the decimated signed sample trace. */
class SEightBitWaveform : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SEightBitWaveform) {}
		SLATE_ARGUMENT(FLinearColor, BarColor)
		SLATE_ARGUMENT(FLinearColor, BackgroundColor)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Signed samples in [-1, 1], evenly spaced across the widget width. */
	void SetSamples(const TArray<float>& InSamples);

	/** Amplitude peaks per bucket (used as a faint underlay). */
	void SetPeaks(const TArray<float>& InPeaks);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

	virtual FVector2D ComputeDesiredSize(float) const override;

private:
	TArray<float> Samples;
	TArray<float> Peaks;
	FLinearColor BarColor = FLinearColor(0.35f, 0.85f, 0.45f, 1.0f);
	FLinearColor BackgroundColor = FLinearColor(0.02f, 0.02f, 0.02f, 1.0f);
};
