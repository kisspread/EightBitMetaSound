#include "MetasoundAudioBuffer.h"
#include "MetasoundExecutableOperator.h"
#include "MetasoundFacade.h"
#include "MetasoundNodeRegistrationMacro.h"
#include "MetasoundParamHelper.h"
#include "MetasoundPrimitives.h"
#include "MetasoundStandardNodesNames.h"
#include "MetasoundTrigger.h"

#include "EightBitSynthDSP.h"
#include "EightBitSynthTypes.h"
#include "Misc/AutomationTest.h"

#define LOCTEXT_NAMESPACE "EightBitMetaSound_VoiceNode"

namespace EightBitMetaSound
{
	using namespace Metasound;

	namespace VoiceVertexNames
	{
		METASOUND_PARAM(InputPlay, "Play", "Trigger to (re)start the 8-bit voice.");
		METASOUND_PARAM(InputWaveShape, "Wave Shape", "0=Square, 1=Sawtooth, 2=Sine, 3=Noise.");
		METASOUND_PARAM(InputAttack, "Attack", "Envelope attack time slider [0..1].");
		METASOUND_PARAM(InputSustain, "Sustain", "Envelope sustain time slider [0..1].");
		METASOUND_PARAM(InputPunch, "Sustain Punch", "Envelope sustain punch [0..1].");
		METASOUND_PARAM(InputDecay, "Decay", "Envelope decay time slider [0..1].");
		METASOUND_PARAM(InputBaseFrequency, "Start Frequency", "Start frequency slider [0..1].");
		METASOUND_PARAM(InputFrequencyLimit, "Min Frequency", "Minimum frequency cutoff slider [0..1].");
		METASOUND_PARAM(InputFrequencySlide, "Slide", "Frequency slide [-1..1].");
		METASOUND_PARAM(InputFrequencyDeltaSlide, "Delta Slide", "Frequency slide acceleration [-1..1].");
		METASOUND_PARAM(InputVibratoDepth, "Vibrato Depth", "Vibrato depth [0..1].");
		METASOUND_PARAM(InputVibratoSpeed, "Vibrato Speed", "Vibrato speed [0..1].");
		METASOUND_PARAM(InputArpeggioMod, "Arpeggio Mod", "Arpeggio pitch multiplier [-1..1].");
		METASOUND_PARAM(InputArpeggioSpeed, "Arpeggio Speed", "Arpeggio change speed [0..1].");
		METASOUND_PARAM(InputDutyCycle, "Duty Cycle", "Square wave duty cycle [0..1].");
		METASOUND_PARAM(InputDutySweep, "Duty Sweep", "Duty cycle sweep [-1..1].");
		METASOUND_PARAM(InputRetriggerRate, "Retrigger Rate", "Voice retrigger rate [0..1].");
		METASOUND_PARAM(InputFlangerOffset, "Flanger Offset", "Comb flanger offset [-1..1].");
		METASOUND_PARAM(InputFlangerSweep, "Flanger Sweep", "Comb flanger sweep [-1..1].");
		METASOUND_PARAM(InputLowPassCutoff, "Low Pass Cutoff", "Low-pass cutoff [0..1].");
		METASOUND_PARAM(InputLowPassSweep, "Low Pass Sweep", "Low-pass cutoff sweep [-1..1].");
		METASOUND_PARAM(InputLowPassResonance, "Low Pass Resonance", "Low-pass resonance [0..1].");
		METASOUND_PARAM(InputHighPassCutoff, "High Pass Cutoff", "High-pass cutoff [0..1].");
		METASOUND_PARAM(InputHighPassSweep, "High Pass Sweep", "High-pass cutoff sweep [-1..1].");
		METASOUND_PARAM(InputVolume, "Volume", "Output volume slider [0..1].");
		METASOUND_PARAM(InputSeed, "Seed", "Deterministic noise seed (-1 = random).");
		METASOUND_PARAM(InputSampleRateMode, "Sample Rate Mode", "0=44k, 1=22k, 2=11k, 3=8k.");
		METASOUND_PARAM(InputBitDepth, "Bit Depth", "8 or 16.");
		METASOUND_PARAM(InputFormatCrush, "Format Crush", "Apply sample-rate/bit-depth crushing while playing.");

		METASOUND_PARAM(OutputAudio, "Out Audio", "Synthesized 8-bit audio.");
		METASOUND_PARAM(OutputOnFinished, "On Finished", "Triggered on the exact sample the voice ends.");
	}

	class FEightBitVoiceOperator : public TExecutableOperator<FEightBitVoiceOperator>
	{
	public:
		FEightBitVoiceOperator(const FOperatorSettings& Settings,
			const FTriggerReadRef& InPlay,
			const FInt32ReadRef& InWaveShape,
			const FFloatReadRef& InAttack,
			const FFloatReadRef& InSustain,
			const FFloatReadRef& InPunch,
			const FFloatReadRef& InDecay,
			const FFloatReadRef& InBaseFrequency,
			const FFloatReadRef& InFrequencyLimit,
			const FFloatReadRef& InFrequencySlide,
			const FFloatReadRef& InFrequencyDeltaSlide,
			const FFloatReadRef& InVibratoDepth,
			const FFloatReadRef& InVibratoSpeed,
			const FFloatReadRef& InArpeggioMod,
			const FFloatReadRef& InArpeggioSpeed,
			const FFloatReadRef& InDutyCycle,
			const FFloatReadRef& InDutySweep,
			const FFloatReadRef& InRetriggerRate,
			const FFloatReadRef& InFlangerOffset,
			const FFloatReadRef& InFlangerSweep,
			const FFloatReadRef& InLowPassCutoff,
			const FFloatReadRef& InLowPassSweep,
			const FFloatReadRef& InLowPassResonance,
			const FFloatReadRef& InHighPassCutoff,
			const FFloatReadRef& InHighPassSweep,
			const FFloatReadRef& InVolume,
			const FInt32ReadRef& InSeed,
			const FInt32ReadRef& InSampleRateMode,
			const FInt32ReadRef& InBitDepth,
			const FBoolReadRef& InFormatCrush)
			: Play(InPlay)
			, WaveShape(InWaveShape)
			, Attack(InAttack)
			, Sustain(InSustain)
			, Punch(InPunch)
			, Decay(InDecay)
			, BaseFrequency(InBaseFrequency)
			, FrequencyLimit(InFrequencyLimit)
			, FrequencySlide(InFrequencySlide)
			, FrequencyDeltaSlide(InFrequencyDeltaSlide)
			, VibratoDepth(InVibratoDepth)
			, VibratoSpeed(InVibratoSpeed)
			, ArpeggioMod(InArpeggioMod)
			, ArpeggioSpeed(InArpeggioSpeed)
			, DutyCycle(InDutyCycle)
			, DutySweep(InDutySweep)
			, RetriggerRate(InRetriggerRate)
			, FlangerOffset(InFlangerOffset)
			, FlangerSweep(InFlangerSweep)
			, LowPassCutoff(InLowPassCutoff)
			, LowPassSweep(InLowPassSweep)
			, LowPassResonance(InLowPassResonance)
			, HighPassCutoff(InHighPassCutoff)
			, HighPassSweep(InHighPassSweep)
			, Volume(InVolume)
			, Seed(InSeed)
			, SampleRateMode(InSampleRateMode)
			, BitDepth(InBitDepth)
			, FormatCrush(InFormatCrush)
			, AudioOut(FAudioBufferWriteRef::CreateNew(Settings))
			, OnFinished(FTriggerWriteRef::CreateNew(Settings))
			, SampleRate(Settings.GetSampleRate())
		{
			AudioOut->Zero(); OnFinished->Reset(); Voice.Stop();
		}

		static const FNodeClassMetadata& GetNodeInfo()
		{
			auto CreateNodeClassMetadata = []() -> FNodeClassMetadata
			{
				FVertexInterface NodeInterface = DeclareVertexInterface();

				FNodeClassMetadata Metadata
				{
					FNodeClassName { "EightBitMetaSound", "Voice", "" },
					1, // Major Version
					0, // Minor Version
					METASOUND_LOCTEXT("EightBitVoiceDisplayName", "8-Bit Voice"),
					METASOUND_LOCTEXT("EightBitVoiceDesc", "Retro 8-bit procedural sound effect voice (8x oversampled, bit-crushed, one-shot)."),
					PluginAuthor,
					PluginNodeMissingPrompt,
					NodeInterface,
					{ METASOUND_LOCTEXT("EightBitCategory", "8-Bit Synthesizer") },
					{ METASOUND_LOCTEXT("EightBitKeyword", "8bit"), METASOUND_LOCTEXT("SfxKeyword", "Sfx"), METASOUND_LOCTEXT("ChiptuneKeyword", "Chiptune") },
					FNodeDisplayStyle()
				};

				return Metadata;
			};

			static const FNodeClassMetadata Metadata = CreateNodeClassMetadata();
			return Metadata;
		}

		static const FVertexInterface& DeclareVertexInterface()
		{
			using namespace VoiceVertexNames;

			static const FVertexInterface Interface(
				FInputVertexInterface(
					TInputDataVertex<FTrigger>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputPlay)),
					TInputDataVertex<int32>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputWaveShape), 0),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputAttack), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputSustain), 0.3f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputPunch), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputDecay), 0.4f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputBaseFrequency), 0.3f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputFrequencyLimit), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputFrequencySlide), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputFrequencyDeltaSlide), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputVibratoDepth), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputVibratoSpeed), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputArpeggioMod), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputArpeggioSpeed), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputDutyCycle), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputDutySweep), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputRetriggerRate), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputFlangerOffset), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputFlangerSweep), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputLowPassCutoff), 1.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputLowPassSweep), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputLowPassResonance), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputHighPassCutoff), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputHighPassSweep), 0.0f),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputVolume), 0.5f),
					TInputDataVertex<int32>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputSeed), 1337),
					TInputDataVertex<int32>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputSampleRateMode), 0),
					TInputDataVertex<int32>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputBitDepth), 8),
					TInputDataVertex<bool>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputFormatCrush), true)
				),
				FOutputVertexInterface(
					TOutputDataVertex<FAudioBuffer>(METASOUND_GET_PARAM_NAME_AND_METADATA(OutputAudio)),
					TOutputDataVertex<FTrigger>(METASOUND_GET_PARAM_NAME_AND_METADATA(OutputOnFinished))
				)
			);

			return Interface;
		}

		virtual void BindInputs(FInputVertexInterfaceData& InOutVertexData) override
		{
			using namespace VoiceVertexNames;

			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputPlay), Play);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputWaveShape), WaveShape);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputAttack), Attack);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputSustain), Sustain);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputPunch), Punch);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputDecay), Decay);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputBaseFrequency), BaseFrequency);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputFrequencyLimit), FrequencyLimit);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputFrequencySlide), FrequencySlide);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputFrequencyDeltaSlide), FrequencyDeltaSlide);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputVibratoDepth), VibratoDepth);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputVibratoSpeed), VibratoSpeed);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputArpeggioMod), ArpeggioMod);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputArpeggioSpeed), ArpeggioSpeed);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputDutyCycle), DutyCycle);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputDutySweep), DutySweep);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputRetriggerRate), RetriggerRate);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputFlangerOffset), FlangerOffset);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputFlangerSweep), FlangerSweep);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputLowPassCutoff), LowPassCutoff);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputLowPassSweep), LowPassSweep);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputLowPassResonance), LowPassResonance);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputHighPassCutoff), HighPassCutoff);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputHighPassSweep), HighPassSweep);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputVolume), Volume);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputSeed), Seed);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputSampleRateMode), SampleRateMode);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputBitDepth), BitDepth);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(InputFormatCrush), FormatCrush);
		}

		virtual void BindOutputs(FOutputVertexInterfaceData& InOutVertexData) override
		{
			using namespace VoiceVertexNames;

			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(OutputAudio), AudioOut);
			InOutVertexData.BindReadVertex(METASOUND_GET_PARAM_NAME(OutputOnFinished), OnFinished);
		}

		static TUniquePtr<IOperator> CreateOperator(const FBuildOperatorParams& InParams, FBuildResults& OutResults)
		{
			using namespace VoiceVertexNames;
			const FInputVertexInterfaceData& InputData = InParams.InputData;

			return MakeUnique<FEightBitVoiceOperator>(InParams.OperatorSettings,
				InputData.GetOrCreateDefaultDataReadReference<FTrigger>(METASOUND_GET_PARAM_NAME(InputPlay), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<int32>(METASOUND_GET_PARAM_NAME(InputWaveShape), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputAttack), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputSustain), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputPunch), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputDecay), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputBaseFrequency), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputFrequencyLimit), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputFrequencySlide), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputFrequencyDeltaSlide), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputVibratoDepth), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputVibratoSpeed), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputArpeggioMod), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputArpeggioSpeed), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputDutyCycle), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputDutySweep), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputRetriggerRate), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputFlangerOffset), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputFlangerSweep), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputLowPassCutoff), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputLowPassSweep), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputLowPassResonance), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputHighPassCutoff), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputHighPassSweep), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputVolume), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<int32>(METASOUND_GET_PARAM_NAME(InputSeed), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<int32>(METASOUND_GET_PARAM_NAME(InputSampleRateMode), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<int32>(METASOUND_GET_PARAM_NAME(InputBitDepth), InParams.OperatorSettings),
				InputData.GetOrCreateDefaultDataReadReference<bool>(METASOUND_GET_PARAM_NAME(InputFormatCrush), InParams.OperatorSettings));
		}

		void Reset(const IOperator::FResetParams& InParams)
		{
			AudioOut->Zero();
			OnFinished->Reset();
			Voice.Stop();
			SampleRate = InParams.OperatorSettings.GetSampleRate();
		}

		void Execute()
		{
			OnFinished->AdvanceBlock();
			AudioOut->Zero();
			auto RenderRange=[this](int32 Start,int32 End)
			{
				if(End<=Start||!Voice.IsActive())return;
				int32 Finished=INDEX_NONE;
				Voice.RenderBlock(SampleRate,AudioOut->GetData()+Start,End-Start,Finished);
				if(Finished!=INDEX_NONE)OnFinished->TriggerFrame(Start+Finished);
			};
			Play->ExecuteBlock(RenderRange,[this,&RenderRange](int32 Start,int32 End)
			{
				Voice.Init(MakeParams(),*FormatCrush);RenderRange(Start,End);
			});
		}
#if WITH_DEV_AUTOMATION_TESTS
		const FAudioBuffer& TestAudio() const{return *AudioOut;}
		const FTrigger& TestFinished() const{return *OnFinished;}
#endif
	private:
		FEightBitSynthParams MakeParams() const
		{
			FEightBitSynthParams P;
			const int32 ShapeIdx = FMath::Clamp(*WaveShape, 0, 3);
			P.WaveShape = static_cast<EEightBitWaveShape>(ShapeIdx);
			P.EnvAttack = *Attack;
			P.EnvSustain = *Sustain;
			P.EnvPunch = *Punch;
			P.EnvDecay = *Decay;
			P.BaseFreq = *BaseFrequency;
			P.FreqLimit = *FrequencyLimit;
			P.FreqRamp = *FrequencySlide;
			P.FreqDeltaRamp = *FrequencyDeltaSlide;
			P.VibStrength = *VibratoDepth;
			P.VibSpeed = *VibratoSpeed;
			P.ArpMod = *ArpeggioMod;
			P.ArpSpeed = *ArpeggioSpeed;
			P.Duty = *DutyCycle;
			P.DutyRamp = *DutySweep;
			P.RepeatSpeed = *RetriggerRate;
			P.FlangerOffset = *FlangerOffset;
			P.FlangerRamp = *FlangerSweep;
			P.LpfFreq = *LowPassCutoff;
			P.LpfRamp = *LowPassSweep;
			P.LpfResonance = *LowPassResonance;
			P.HpfFreq = *HighPassCutoff;
			P.HpfRamp = *HighPassSweep;
			P.SoundVolume = *Volume;
			P.Seed = *Seed;
			P.SampleRateMode = FEightBitSynthParams::HzToSampleRateMode(
				FMath::Clamp(*SampleRateMode, 0, 3) == 0 ? 44100 :
				FMath::Clamp(*SampleRateMode, 0, 3) == 1 ? 22050 :
				FMath::Clamp(*SampleRateMode, 0, 3) == 2 ? 11025 : 8000);
			P.BitDepth = (*BitDepth == 8) ? EEightBitBitDepth::Bits8 : EEightBitBitDepth::Bits16;
			return P;
		}

		FTriggerReadRef Play;
		FInt32ReadRef WaveShape;
		FFloatReadRef Attack;
		FFloatReadRef Sustain;
		FFloatReadRef Punch;
		FFloatReadRef Decay;
		FFloatReadRef BaseFrequency;
		FFloatReadRef FrequencyLimit;
		FFloatReadRef FrequencySlide;
		FFloatReadRef FrequencyDeltaSlide;
		FFloatReadRef VibratoDepth;
		FFloatReadRef VibratoSpeed;
		FFloatReadRef ArpeggioMod;
		FFloatReadRef ArpeggioSpeed;
		FFloatReadRef DutyCycle;
		FFloatReadRef DutySweep;
		FFloatReadRef RetriggerRate;
		FFloatReadRef FlangerOffset;
		FFloatReadRef FlangerSweep;
		FFloatReadRef LowPassCutoff;
		FFloatReadRef LowPassSweep;
		FFloatReadRef LowPassResonance;
		FFloatReadRef HighPassCutoff;
		FFloatReadRef HighPassSweep;
		FFloatReadRef Volume;
		FInt32ReadRef Seed;
		FInt32ReadRef SampleRateMode;
		FInt32ReadRef BitDepth;
		FBoolReadRef FormatCrush;

		FAudioBufferWriteRef AudioOut;
		FTriggerWriteRef OnFinished;

		FEightBitSynthDSP Voice;
		float SampleRate = 44100.0f;
	};

	using FEightBitVoiceNode = TNodeFacade<FEightBitVoiceOperator>;

	METASOUND_REGISTER_NODE(FEightBitVoiceNode)
}

#undef LOCTEXT_NAMESPACE
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamSFXLegacyTriggerTest,"DreamSFX.Compatibility.LegacyMultiplePlay",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FDreamSFXLegacyTriggerTest::RunTest(const FString&)
{
 using namespace Metasound;
 const FOperatorSettings Settings(48000.0f,187.5f);
 auto Play=FTriggerWriteRef::CreateNew(Settings);auto Zero=FFloatReadRef::CreateNew(0.0f);auto One=FFloatReadRef::CreateNew(1.0f);auto Sustain=FFloatReadRef::CreateNew(.3f);auto Decay=FFloatReadRef::CreateNew(.4f);auto Volume=FFloatReadRef::CreateNew(.5f);
 auto Shape=FInt32ReadRef::CreateNew(0);auto Seed=FInt32ReadRef::CreateNew(1337);auto Mode=FInt32ReadRef::CreateNew(0);auto Bits=FInt32ReadRef::CreateNew(8);auto Crush=FBoolReadRef::CreateNew(true);
 EightBitMetaSound::FEightBitVoiceOperator Node(Settings,Play,Shape,
  Zero,Sustain,Zero,Decay,Sustain,Zero,Zero,Zero,Zero,Zero,Zero,Zero,Zero,Zero,Zero,Zero,Zero,One,Zero,Zero,Zero,Zero,Volume,Seed,Mode,Bits,Crush);
 FEightBitSynthParams Params;Params.WaveShape=EEightBitWaveShape::Square;Params.Seed=1337;
 FEightBitSynthDSP Reference;TArray<float> Expected;Expected.SetNumZeroed(Settings.GetNumFramesPerBlock());bool Same=true,PrefixAudible=false;
 for(int32 Block=0;Block<4;++Block)
 {
  Play->Reset();TArray<int32> Starts;
  if(Block==0)Starts={17,101};if(Block==2)Starts={53,177};
  for(int32 Frame:Starts)Play->TriggerFrame(Frame);
  Node.Execute();FMemory::Memzero(Expected.GetData(),Expected.Num()*sizeof(float));
  int32 Cursor=0;auto Range=[&](int32 End){if(Reference.IsActive()){int32 Finished;Reference.RenderBlock(48000,Expected.GetData()+Cursor,End-Cursor,Finished);}Cursor=End;};
  for(int32 Frame:Starts){Range(Frame);Reference.Init(Params,true);}Range(Expected.Num());
  const float* Actual=Node.TestAudio().GetData();for(int32 F=0;F<Expected.Num();++F){Same&=Actual[F]==Expected[F];if(Block==2&&F<53)PrefixAudible|=Actual[F]!=0;}
 }
 TestTrue(TEXT("Legacy multi-trigger actual operator PCM equals segmented DSP"),Same);
 TestTrue(TEXT("Already-playing prefix before later-block restart retained"),PrefixAudible);
 return true;
}
#endif
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamSFXLegacyFinishMatrix,"DreamSFX.Compatibility.LegacyFinishMatrix",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FDreamSFXLegacyFinishMatrix::RunTest(const FString&)
{
 using namespace Metasound;int32 Cases=0;
 for(int32 Rate:{44100,48000,96000})for(int32 OutputMode=0;OutputMode<4;++OutputMode)for(int32 Depth:{8,16})
 {
  const FOperatorSettings Settings(float(Rate),float(Rate)/256);auto Play=FTriggerWriteRef::CreateNew(Settings);
  auto Zero=FFloatReadRef::CreateNew(0.0f);auto One=FFloatReadRef::CreateNew(1.0f);auto Sustain=FFloatReadRef::CreateNew(.13f);auto Decay=FFloatReadRef::CreateNew(.14f);auto Frequency=FFloatReadRef::CreateNew(.3f);auto Volume=FFloatReadRef::CreateNew(.5f);
  auto Shape=FInt32ReadRef::CreateNew(0);auto Seed=FInt32ReadRef::CreateNew(1337);auto Mode=FInt32ReadRef::CreateNew(OutputMode);auto Bits=FInt32ReadRef::CreateNew(Depth);auto Crush=FBoolReadRef::CreateNew(true);
  EightBitMetaSound::FEightBitVoiceOperator Node(Settings,Play,Shape,
   Zero,Sustain,Zero,Decay,Frequency,Zero,Zero,Zero,Zero,Zero,Zero,Zero,Zero,Zero,Zero,Zero,Zero,One,Zero,Zero,Zero,Zero,Volume,Seed,Mode,Bits,Crush);
  FEightBitSynthParams P;P.EnvSustain=.13f;P.EnvDecay=.14f;P.SampleRateMode=FEightBitSynthParams::HzToSampleRateMode(OutputMode==0?44100:OutputMode==1?22050:OutputMode==2?11025:8000);P.BitDepth=Depth==8?EEightBitBitDepth::Bits8:EEightBitBitDepth::Bits16;
  FEightBitSynthDSP Ref;float Expected[256];TArray<int64> ActualEnds,ReferenceEnds;bool Equal=true,Finite=true,Audible=false;
  for(int32 Block=0;Block<100;++Block)
  {
   Play->Reset();if(Block==0)Play->TriggerFrame(17);Node.Execute();FMemory::Memzero(Expected,sizeof(Expected));
   const int32 Offset=Block==0?17:0;if(Block==0)Ref.Init(P,true);int32 Finished=INDEX_NONE;
   if(Ref.IsActive())Ref.RenderBlock(float(Rate),Expected+Offset,256-Offset,Finished);
   if(Finished!=INDEX_NONE)ReferenceEnds.Add(int64(Block)*256+Offset+Finished);
   for(int32 Frame:Node.TestFinished().GetTriggeredFrames())if(Frame<256)ActualEnds.Add(int64(Block)*256+Frame);
   const float* Actual=Node.TestAudio().GetData();for(int32 F=0;F<256;++F){Equal&=Actual[F]==Expected[F];Finite&=FMath::IsFinite(Actual[F]);Audible|=Actual[F]!=0;}
  }
  TestTrue(TEXT("Legacy format matrix actual PCM exactly matches DSP"),Equal&&Finite&&Audible);TestTrue(TEXT("Natural finish exact once at DSP frame"),ActualEnds.Num()==1&&ActualEnds==ReferenceEnds);
  AddInfo(FString::Printf(TEXT("Legacy finish host=%d mode=%d bits=%d frame=%lld"),Rate,OutputMode,Depth,ActualEnds.Num()?ActualEnds[0]:-1));++Cases;
 }
 TestEqual(TEXT("All format combinations executed"),Cases,24);return true;
}
#endif
