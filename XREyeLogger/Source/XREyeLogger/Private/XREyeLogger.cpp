// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.
#include "XREyeLogger.h"

#define LOCTEXT_NAMESPACE "FXREyeLoggerModule"

void FXREyeLoggerModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FXREyeLoggerModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FXREyeLoggerModule, XREyeLogger)