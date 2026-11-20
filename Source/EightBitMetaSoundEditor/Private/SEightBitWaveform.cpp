#include "SEightBitWaveform.h"

#include "Rendering/DrawElements.h"

void SEightBitWaveform::Construct(const FArguments& InArgs)
{
	BarColor = InArgs._BarColor;
	BackgroundColor = InArgs._BackgroundColor;
}

void SEightBitWaveform::SetSamples(const TArray<float>& InSamples)
{
	Samples = InSamples;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SEightBitWaveform::SetPeaks(const TArray<float>& InPeaks)
{
	Peaks = InPeaks;
	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2D SEightBitWaveform::ComputeDesiredSize(float) const
{
	return FVector2D(300.0f, 96.0f);
}

int32 SEightBitWaveform::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));

	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(),
		WhiteBrush,
		ESlateDrawEffect::None,
		BackgroundColor);

	const float MidY = Size.Y * 0.5f;
	const float HalfHeight = MidY - 2.0f;

	// Centre line
	{
		TArray<FVector2D> AxisPoints;
		AxisPoints.Add(FVector2D(0.0f, MidY));
		AxisPoints.Add(FVector2D(Size.X, MidY));
		FSlateDrawElement::MakeLines(
			OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), AxisPoints,
			ESlateDrawEffect::None, FLinearColor(0.22f, 0.24f, 0.27f, 1.0f), false, 1.0f);
	}

	if (Peaks.Num() > 1)
	{
		// Amplitude envelope silhouette: upper edge left->right, lower edge right->left
		TArray<FVector2D> Outline;
		Outline.Reserve(Peaks.Num() * 2 + 1);
		for (int32 i = 0; i < Peaks.Num(); ++i)
		{
			const float X = Size.X * static_cast<float>(i) / static_cast<float>(Peaks.Num() - 1);
			const float Amp = FMath::Clamp(Peaks[i], 0.0f, 1.0f) * HalfHeight;
			Outline.Add(FVector2D(X, MidY - Amp));
		}
		for (int32 i = Peaks.Num() - 1; i >= 0; --i)
		{
			const float X = Size.X * static_cast<float>(i) / static_cast<float>(Peaks.Num() - 1);
			const float Amp = FMath::Clamp(Peaks[i], 0.0f, 1.0f) * HalfHeight;
			Outline.Add(FVector2D(X, MidY + Amp));
		}
		const FVector2D FirstPoint = Outline[0];
		Outline.Add(FirstPoint);

		FSlateDrawElement::MakeLines(
			OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(), Outline,
			ESlateDrawEffect::None, BarColor, true, 1.0f);
	}
	else if (Samples.Num() > 1)
	{
		TArray<FVector2D> Points;
		Points.Reserve(Samples.Num());
		for (int32 i = 0; i < Samples.Num(); ++i)
		{
			const float X = Size.X * static_cast<float>(i) / static_cast<float>(Samples.Num() - 1);
			const float Y = MidY - FMath::Clamp(Samples[i], -1.0f, 1.0f) * HalfHeight;
			Points.Add(FVector2D(X, Y));
		}
		FSlateDrawElement::MakeLines(
			OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(), Points,
			ESlateDrawEffect::None, BarColor, true, 1.0f);
	}

	return LayerId + 3;
}