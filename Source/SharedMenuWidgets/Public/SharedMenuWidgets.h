// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "Modules/ModuleManager.h"

class FSharedMenuWidgetsModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
