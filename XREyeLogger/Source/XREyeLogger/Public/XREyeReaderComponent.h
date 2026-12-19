// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "XREyeTypes.h"
#include "XREyeReaderComponent.generated.h"

/**
 * Reads per-eye gaze from Google's Android XR eye-tracking subsystem every frame and
 * converts it into an FXREyeSample with a validity status per eye.
 * The only class in XREyeLogger that touches Google's API.
 */
UCLASS(ClassGroup = (XREyeLogger), meta = (BlueprintSpawnableComponent))
class XREYELOGGER_API UXREyeReaderComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UXREyeReaderComponent();

	/** Start Android XR eye tracking at BeginPlay if it isn't already running (also requests permission). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "XREyeLogger")
	bool bAutoStartTracking = true;

	/** Fine (precise gaze) or coarse eye tracking. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "XREyeLogger")
	bool bFineMode = true;

	/** Consecutive frames of identical gaze before an eye is marked Stale (frozen stream). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "XREyeLogger", meta = (ClampMin = "1"))
	int32 StaleFrameThreshold = 10;

	/** The most recent sample. Read by the logger and the display. */
	UFUNCTION(BlueprintPure, Category = "XREyeLogger")
	FXREyeSample GetLatestSample() const { return Latest; }

	/** True while Android XR eye tracking is running. */
	UFUNCTION(BlueprintPure, Category = "XREyeLogger")
	bool IsTracking() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

private:
	FXREyeSample Latest;
	FTransform PrevLeft, PrevRight;
	int32 RepeatLeft = 0, RepeatRight = 0;
	double StartTime = 0.0;
	bool bStartedTracking = false;
	int32 LeftBlinks = 0, RightBlinks = 0;
	EXREyeStatus PrevLeftStatus = EXREyeStatus::NoData;
	EXREyeStatus PrevRightStatus = EXREyeStatus::NoData;
};
