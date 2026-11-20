#include "EightBitWaveExporter.h"

#include "EightBitSynthDSP.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

void FEightBitWaveExporter::WriteUInt32LE(TArray<uint8>& Out, uint32 Value)
{
	Out.Add(static_cast<uint8>(Value & 0xFF));
	Out.Add(static_cast<uint8>((Value >> 8) & 0xFF));
	Out.Add(static_cast<uint8>((Value >> 16) & 0xFF));
	Out.Add(static_cast<uint8>((Value >> 24) & 0xFF));
}

void FEightBitWaveExporter::WriteUInt16LE(TArray<uint8>& Out, uint16 Value)
{
	Out.Add(static_cast<uint8>(Value & 0xFF));
	Out.Add(static_cast<uint8>((Value >> 8) & 0xFF));
}

void FEightBitWaveExporter::AppendAscii(TArray<uint8>& Out, const ANSICHAR* Text, int32 Len)
{
	for (int32 i = 0; i < Len; ++i)
	{
		Out.Add(static_cast<uint8>(Text[i]));
	}
}

void FEightBitWaveExporter::ComputeWaveformPeaks(const TArray<float>& Samples, int32 NumBuckets, TArray<float>& OutPeaks)
{
	OutPeaks.Reset();
	if (Samples.Num() <= 0 || NumBuckets <= 0)
	{
		return;
	}

	OutPeaks.SetNum(NumBuckets);
	const int32 SamplesPerBucket = FMath::Max(1, Samples.Num() / NumBuckets);

	for (int32 Bucket = 0; Bucket < NumBuckets; ++Bucket)
	{
		const int32 Start = Bucket * SamplesPerBucket;
		const int32 End = FMath::Min(Start + SamplesPerBucket, Samples.Num());
		float Peak = 0.0f;
		for (int32 i = Start; i < End; ++i)
		{
			Peak = FMath::Max(Peak, FMath::Abs(Samples[i]));
		}
		OutPeaks[Bucket] = FMath::Clamp(Peak, 0.0f, 1.0f);
	}
}

bool FEightBitWaveExporter::ExportRawFloat32(const FEightBitSynthParams& InParams, const FString& FilePath, FEightBitRenderResult& OutResult)
{
	TArray<float> Samples;
	int32 Clipped = 0;
	FEightBitSynthDSP::RenderOffline(InParams, Samples, Clipped);

	const FString FinalPath = FPaths::ChangeExtension(FilePath, TEXT("raw"));
	TArray<uint8> Bytes;
	Bytes.SetNumUninitialized(Samples.Num() * sizeof(float));
	if (Samples.Num() > 0)
	{
		FMemory::Memcpy(Bytes.GetData(), Samples.GetData(), Bytes.Num());
	}

	if (!FFileHelper::SaveArrayToFile(Bytes, *FinalPath))
	{
		return false;
	}

	OutResult.NormalizedSamples = MoveTemp(Samples);
	OutResult.SampleRateHz = FEightBitSynthParams::SampleRateModeToHz(InParams.SampleRateMode);
	OutResult.BitDepth = FEightBitSynthParams::BitDepthToInt(InParams.BitDepth);
	OutResult.NumSamples = OutResult.NormalizedSamples.Num();
	OutResult.NumClipped = Clipped;
	OutResult.DurationSeconds = (OutResult.SampleRateHz > 0)
		? (static_cast<float>(OutResult.NumSamples) / static_cast<float>(OutResult.SampleRateHz))
		: 0.0f;
	OutResult.FileSizeBytes = Bytes.Num();
	ComputeWaveformPeaks(OutResult.NormalizedSamples, 256, OutResult.WaveformPeaks);
	ComputeWaveformSamples(OutResult.NormalizedSamples, 512, OutResult.WaveformSamples);
	return true;
}

bool FEightBitWaveExporter::ExportWav(const FEightBitSynthParams& InParams, const FString& FilePath, FEightBitRenderResult& OutResult)
{
	TArray<float> Samples;
	int32 Clipped = 0;
	FEightBitSynthDSP::RenderOffline(InParams, Samples, Clipped);

	const int32 SampleRate = FEightBitSynthParams::SampleRateModeToHz(InParams.SampleRateMode);
	const int32 BitDepth = FEightBitSynthParams::BitDepthToInt(InParams.BitDepth);
	const int32 BytesPerSample = BitDepth / 8;
	const uint32 DataSize = static_cast<uint32>(Samples.Num() * BytesPerSample);

	TArray<uint8> Bytes;
	Bytes.Reserve(44 + DataSize);

	AppendAscii(Bytes, "RIFF", 4);
	WriteUInt32LE(Bytes, 36 + DataSize);
	AppendAscii(Bytes, "WAVE", 4);
	AppendAscii(Bytes, "fmt ", 4);
	WriteUInt32LE(Bytes, 16);
	WriteUInt16LE(Bytes, 1);                                     // PCM
	WriteUInt16LE(Bytes, 1);                                     // mono
	WriteUInt32LE(Bytes, static_cast<uint32>(SampleRate));
	WriteUInt32LE(Bytes, static_cast<uint32>(SampleRate * BytesPerSample));
	WriteUInt16LE(Bytes, static_cast<uint16>(BytesPerSample));
	WriteUInt16LE(Bytes, static_cast<uint16>(BitDepth));
	AppendAscii(Bytes, "data", 4);
	WriteUInt32LE(Bytes, DataSize);

	if (BitDepth == 8)
	{
		for (float Sample : Samples)
		{
			bool bClipped = false;
			Bytes.Add(FEightBitSynthDSP::QuantizeToUInt8(Sample, bClipped));
		}
	}
	else
	{
		Bytes.AddUninitialized(Samples.Num() * 2);
		uint8* Cursor = Bytes.GetData() + Bytes.Num() - Samples.Num() * 2;
		for (float Sample : Samples)
		{
			bool bClipped = false;
			const int16 Q = FEightBitSynthDSP::QuantizeToInt16(Sample, bClipped);
			*Cursor++ = static_cast<uint8>(Q & 0xFF);
			*Cursor++ = static_cast<uint8>((Q >> 8) & 0xFF);
		}
	}

	FString FinalPath = FilePath;
	if (!FinalPath.EndsWith(TEXT(".wav"), ESearchCase::IgnoreCase))
	{
		FinalPath += TEXT(".wav");
	}

	if (!FFileHelper::SaveArrayToFile(Bytes, *FinalPath))
	{
		return false;
	}

	OutResult.NormalizedSamples = MoveTemp(Samples);
	OutResult.SampleRateHz = SampleRate;
	OutResult.BitDepth = BitDepth;
	OutResult.NumSamples = OutResult.NormalizedSamples.Num();
	OutResult.NumClipped = Clipped;
	OutResult.DurationSeconds = (SampleRate > 0)
		? (static_cast<float>(OutResult.NumSamples) / static_cast<float>(SampleRate))
		: 0.0f;
	OutResult.FileSizeBytes = Bytes.Num();
	ComputeWaveformPeaks(OutResult.NormalizedSamples, 256, OutResult.WaveformPeaks);
	ComputeWaveformSamples(OutResult.NormalizedSamples, 512, OutResult.WaveformSamples);
	return true;
}

void FEightBitWaveExporter::ComputeWaveformSamples(const TArray<float>& Samples, int32 NumPoints, TArray<float>& OutSamples)
{
	OutSamples.Reset();
	if (Samples.Num() <= 0 || NumPoints <= 0)
	{
		return;
	}

	OutSamples.SetNum(NumPoints);
	const int32 Step = FMath::Max(1, Samples.Num() / NumPoints);
	for (int32 i = 0; i < NumPoints; ++i)
	{
		OutSamples[i] = FMath::Clamp(Samples[FMath::Min(i * Step, Samples.Num() - 1)], -1.0f, 1.0f);
	}
}