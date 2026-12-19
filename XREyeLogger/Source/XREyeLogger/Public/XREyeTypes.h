// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#pragma once

#include "CoreMinimal.h"
#include "XREyeTypes.generated.h"

/** Validity of one eye in one sample. */
UENUM(BlueprintType)
enum class EXREyeStatus : uint8
{
	NoData   UMETA(DisplayName = "NoData"),
	Invalid  UMETA(DisplayName = "Invalid"),
	Shut     UMETA(DisplayName = "Shut"),
	Stale    UMETA(DisplayName = "Stale"),
	Valid    UMETA(DisplayName = "Valid")
};

/** Which eyes the headset reports as tracked. */
UENUM(BlueprintType)
enum class EXREyeTrackingMode : uint8
{
	NotTracking UMETA(DisplayName = "NotTracking"),
	Right       UMETA(DisplayName = "Right"),
	Left        UMETA(DisplayName = "Left"),
	Both        UMETA(DisplayName = "Both")
};

/** One eye. Origin and Direction mean something only when Status == Valid. */
USTRUCT(BlueprintType)
struct XREYELOGGER_API FXREyeData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	EXREyeStatus Status = EXREyeStatus::NoData;

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	FVector Origin = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	FVector Direction = FVector::ForwardVector;

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	int32 BlinkCount = 0;
};

/** Both eyes at one instant, shared by the reader, logger and display. */
USTRUCT(BlueprintType)
struct XREYELOGGER_API FXREyeSample
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	FXREyeData Left;

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	FXREyeData Right;

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	EXREyeTrackingMode TrackingMode = EXREyeTrackingMode::NotTracking;

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	double Timestamp = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	int64 FrameNumber = 0;
};
/** Plain-text names used in the CSV and on the display. */
XREYELOGGER_API const TCHAR* XREyeStatusToString(EXREyeStatus Status);
XREYELOGGER_API const TCHAR* XREyeTrackingModeToString(EXREyeTrackingMode Mode);
