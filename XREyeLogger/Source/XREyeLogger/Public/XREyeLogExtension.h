// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "XREyeTypes.h"
#include "XREyeLogExtension.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UXREyeLogExtension : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implement this on a component of the same actor as the XREye Logger to add columns to the CSV
 * (for example, the screen classifier's predicted screen). Columns are fixed when a log file opens.
 */
class XREYELOGGER_API IXREyeLogExtension
{
	GENERATED_BODY()

public:
	/** Column names this extension adds. Called once when a log file is opened. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "XREyeLogger")
	TArray<FString> GetExtraColumnHeaders() const;

	/** One value per header, for the sample being written. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "XREyeLogger")
	TArray<FString> GetExtraColumnValues(const FXREyeSample& Sample) const;
};
