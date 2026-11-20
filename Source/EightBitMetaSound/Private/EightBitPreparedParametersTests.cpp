#include "Misc/AutomationTest.h"
#include "EightBitSoundSubsystem.h"
#include "Components/AudioComponent.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamSFXLegacyPreparedParametersTest,"DreamSFX.Compatibility.PreparedLegacyParameters",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FDreamSFXLegacyPreparedParametersTest::RunTest(const FString&)
{
 auto* Subsystem=NewObject<UEightBitSoundSubsystem>();auto* Component=NewObject<UAudioComponent>();
 FEightBitSynthParams P;P.BaseFreq=.72f;P.EnvAttack=.13f;P.SoundVolume=.18f;P.Seed=424242;P.WaveShape=EEightBitWaveShape::Noise;
 TestFalse(TEXT("Fresh prepared component is not playing"),Component->IsPlaying());
 Subsystem->ApplyParamsToComponent(Component,P);
 TestFalse(TEXT("Parameter setup does not implicitly Play"),Component->IsPlaying());
 auto Find=[&](const TCHAR* Name)->const FAudioParameter*{return Component->GetInstanceParameters().FindByPredicate([&](const FAudioParameter& V){return V.ParamName==FName(Name);});};
 for(const TCHAR* Name:{TEXT("Start Frequency"),TEXT("Attack"),TEXT("Volume"),TEXT("Seed"),TEXT("Wave Shape"),TEXT("Format Crush")})if(!TestNotNull(TEXT("Parameter available before first Play"),Find(Name)))return false;
 TestEqual(TEXT("Authored pitch available before first generator"),Find(TEXT("Start Frequency"))->FloatParam,P.BaseFreq);
 TestEqual(TEXT("Authored attack available before first generator"),Find(TEXT("Attack"))->FloatParam,P.EnvAttack);
 TestEqual(TEXT("Authored volume available before first generator"),Find(TEXT("Volume"))->FloatParam,P.SoundVolume);
 TestEqual(TEXT("Seed available before first generator"),Find(TEXT("Seed"))->IntParam,P.Seed);
 TestEqual(TEXT("Waveform available before first generator"),Find(TEXT("Wave Shape"))->IntParam,int32(P.WaveShape));
 TestTrue(TEXT("Format crush available before first generator"),Find(TEXT("Format Crush"))->BoolParam);
 const int32 Count=Component->GetInstanceParameters().Num();P.BaseFreq=.24f;Subsystem->ApplyParamsToComponent(Component,P);
 TestEqual(TEXT("Repeated setup updates value rather than duplicating pins"),Component->GetInstanceParameters().Num(),Count);
 TestEqual(TEXT("Latest setup used"),Find(TEXT("Start Frequency"))->FloatParam,P.BaseFreq);
 Component->DestroyComponent();return true;
}
#endif
