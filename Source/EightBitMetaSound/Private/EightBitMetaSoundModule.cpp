#include "EightBitMetaSoundModule.h"

#include "MetasoundFrontendModuleRegistrationMacros.h"
#include "MetasoundFrontendNodeClassRegistry.h"

DEFINE_LOG_CATEGORY(LogEightBitMetaSound);

void FEightBitMetaSoundModule::StartupModule()
{
	METASOUND_REGISTER_ITEMS_IN_MODULE
	UE_LOG(LogEightBitMetaSound, Log, TEXT("EightBitMetaSound module started and MetaSound items registered."));
}

void FEightBitMetaSoundModule::ShutdownModule()
{
	METASOUND_UNREGISTER_ITEMS_IN_MODULE
}

METASOUND_IMPLEMENT_MODULE_REGISTRATION_LIST
IMPLEMENT_MODULE(FEightBitMetaSoundModule, EightBitMetaSound)
