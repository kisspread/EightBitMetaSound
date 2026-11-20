#pragma once

#include "CoreMinimal.h"
#include "EightBitSynthTypes.h"

/**
 * RIFF/WAVE writer for the 8-bit synthesizer, supporting unsigned 8-bit and
 * signed 16-bit mono PCM output plus a float32 raw dump used for verification.
 */
class EIGHTBITMETASOUND_API FEightBitWaveExporter
{
public:
	/**
	 * Render parameters offline and write a RIFF/WAVE file.
	 * @param FilePath absolute path (extension is forced to .wav)
	 * @param OutResult receives sample count, clip count, duration and waveform peaks
	 */
	static bool ExportWav(const FEightBitSynthParams& InParams, const FString& FilePath, FEightBitRenderResult& OutResult);

	/** Render parameters offline and dump little-endian float32 samples (verification/debug). */
	static bool ExportRawFloat32(const FEightBitSynthParams& InParams, const FString& FilePath, FEightBitRenderResult& OutResult);

	/** Downsample a normalized sample buffer into peak buckets for waveform display. */
	static void ComputeWaveformPeaks(const TArray<float>& Samples, int32 NumBuckets, TArray<float>& OutPeaks);

	/** Decimate a normalized sample buffer into signed points for waveform drawing. */
	static void ComputeWaveformSamples(const TArray<float>& Samples, int32 NumPoints, TArray<float>& OutSamples);

private:
	static void WriteUInt32LE(TArray<uint8>& Out, uint32 Value);
	static void WriteUInt16LE(TArray<uint8>& Out, uint16 Value);
	static void AppendAscii(TArray<uint8>& Out, const ANSICHAR* Text, int32 Len);
};
