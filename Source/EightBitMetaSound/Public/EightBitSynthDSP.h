#pragma once

#include "CoreMinimal.h"
#include "EightBitSynthTypes.h"
#include "Math/RandomStream.h"

/**
 * Pure C++ 8x-oversampled 8-bit procedural sound synthesizer core.
 * Free of UObject dependencies so it can execute directly inside MetaSound audio threads
 * as well as offline rendering and deterministic unit verification.
 */
class EIGHTBITMETASOUND_API FEightBitSynthDSP
{
public:
	static constexpr int32 Oversampling = 8;
	static constexpr int32 BaseSampleRate = 44100;
	static constexpr int32 FlangerBufferSize = 1024;
	static constexpr int32 NoiseBufferSize = 32;

	FEightBitSynthDSP() = default;

	/** Initialize voice state from parameters and start active playback. */
	void Init(const FEightBitSynthParams& InParams, bool bInApplyFormatCrush = true);

	/** Fixed-pitch held square tone for note adapters. Host supplies gate/release.
	 * Legacy Init/one-shot behavior is unchanged; maximum host gate is one hour. */
	void InitHeldToneHz(float FrequencyHz, bool bNoise = false, int32 Seed = 1337, float InDutyCycle = 0.5f);

	/** Stop immediately and clear output. */
	void Stop();

	/** Returns true while voice is still synthesizing. */
	bool IsActive() const { return bActive; }

	/**
	 * Advance the 44.1 kHz synthesis core by one step.
	 * Returns false if the voice has finished (OutSample is 0).
	 */
	bool Step44k(float& OutSample);

	/**
	 * Render a block of audio at an arbitrary host sample rate (e.g. 44100 or 48000 Hz).
	 * When HostSampleRate == 44100, outputs exact 1:1 samples with zero interpolation.
	 * If the voice finishes inside the block, OutFinishedFrame receives the frame index (>= 0),
	 * otherwise INDEX_NONE.
	 */
	void RenderBlock(float HostSampleRate, float* OutBuffer, int32 NumFrames, int32& OutFinishedFrame);

	/**
	 * Render the entire sound effect offline at its configured TargetSampleRate (44100/22050/11025/8000)
	 * using exact block-average decimation and returning normalized float samples [-1..1] plus clip stats.
	 */
	static void RenderOffline(const FEightBitSynthParams& InParams, TArray<float>& OutNormalizedSamples, int32& OutClippedCount);

	/** Quantize a normalized float sample to unsigned 8-bit PCM [0..255] (matching sfxr floor semantics). */
	static uint8 QuantizeToUInt8(float Sample, bool& bOutClipped);

	/** Quantize a normalized float sample to signed 16-bit PCM [-32768..32767]. */
	static int16 QuantizeToInt16(float Sample, bool& bOutClipped);

private:
	void InitForRepeat();
	void RefreshNoiseBuffer();
	bool AdvanceRaw44kSample(double& OutRawSample);

	FEightBitSynthParams Params;
	FRandomStream Rng;

	// Repeat-scoped state (double precision to match IEEE-754 reference without drift)
	double Period = 100.0;
	double PeriodMax = 100.0;
	bool bEnableFrequencyCutoff = false;
	double PeriodMult = 1.0;
	double PeriodMultSlide = 0.0;

	double DutyCycle = 0.5;
	double DutyCycleSlide = 0.0;

	double ArpeggioMultiplier = 1.0;
	int32 ArpeggioTime = 0;

	int32 ElapsedSinceRepeat = 0;
	int32 RepeatTime = 0;

	// Filter & modulator state
	double LpfW = 0.0;
	double LpfWSlide = 1.0;
	double LpfDamping = 0.0;
	bool bEnableLowPassFilter = false;
	double LpfPos = 0.0;
	double LpfVel = 0.0;

	double HpfW = 0.0;
	double HpfWSlide = 1.0;
	double HpfPrev = 0.0;

	double VibratoSpeed = 0.0;
	double VibratoAmplitude = 0.0;
	double VibratoPhase = 0.0;

	int32 EnvelopeLength[3] = { 0, 0, 0 };
	double EnvelopePunch = 0.0;
	int32 EnvelopeStage = 0;
	int32 EnvelopeElapsed = 0;

	double FlangerOffset = 0.0;
	double FlangerOffsetSlide = 0.0;
	double FlangerBuffer[FlangerBufferSize] = { 0.0 };
	int32 FlangerIndex = 0;

	double NoiseBuffer[NoiseBufferSize] = { 0.0 };
	int32 Phase = 0;
	int32 SampleIndex44k = 0;

	double Gain = 1.0;

	// Output format emulation for real-time MetaSound playback
	bool bApplyFormatCrush = true;
	int32 Summands = 1;
	int32 CrushBitDepth = 16;
	double BlockAverageAccum = 0.0;
	int32 BlockAverageCounter = 0;
	float HeldSample = 0.0f;

	// Host sample-rate adapter state (for 48kHz etc.)
	double ResamplePhase = 0.0;
	float PrevResampleSample = 0.0f;
	float CurrResampleSample = 0.0f;
	bool bHasNextResampleSample = false;

	bool bActive = false;
};
