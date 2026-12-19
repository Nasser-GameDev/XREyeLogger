// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.
#pragma once

#include "Modules/ModuleManager.h"

class FXREyeLoggerModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
