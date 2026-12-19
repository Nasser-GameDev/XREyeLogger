// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#include "XREyeReaderComponent.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Subsystems/EngineSubsystem.h"
#include "Components/AndroidXREyeTrackingSubsystem.h"
#include "IXRTrackingSystem.h"//guard skip eye tracking when no XR headset session is Connected 

namespace
{
	UAndroidXREyeTrackingSubsystem* GetEyeSubsystem()
	{
		return GEngine ? GEngine->GetEngineSubsystem<UAndroidXREyeTrackingSubsystem>() : nullptr;
	}
	/** True only when an XR session is running (headset connected and in VR). */
	bool IsXRActive()
	{
		return GEngine && GEngine->XRSystem.IsValid() && GEngine->XRSystem->IsHeadTrackingAllowed();
	}

	EXREyeTrackingMode ToMode(EAndroidXREyeTrackingMode M)
	{
		switch (M)
		{
		case EAndroidXREyeTrackingMode::Left:  return EXREyeTrackingMode::Left;
		case EAndroidXREyeTrackingMode::Right: return EXREyeTrackingMode::Right;
		case EAndroidXREyeTrackingMode::Both:  return EXREyeTrackingMode::Both;
		default:                               return EXREyeTrackingMode::NotTracking;
		}
	}

	/** The validity gate for one eye. */
	void ConvertEye(const FAndroidXREye& In, bool bTracked, int32 StaleThreshold,
		FXREyeData& Out, FTransform& Prev, int32& Repeat)
	{
		Out = FXREyeData();

		if (In.EyeState == EAndroidXREyeState::Shut)
		{
			Out.Status = EXREyeStatus::Shut;
			Repeat = 0;
			return;
		}
		if (In.EyeState != EAndroidXREyeState::Gazing || !bTracked)
		{
			Out.Status = EXREyeStatus::Invalid;
			Repeat = 0;
			return;
		}

		const FTransform& T = In.Transform;
		Repeat = T.Equals(Prev, 1.e-4) ? Repeat + 1 : 0;
		Prev = T;

		Out.Origin    = T.GetLocation();
		Out.Direction = T.GetRotation().GetForwardVector();   // quaternion forward, not rotator X
		Out.Status    = (Repeat >= StaleThreshold) ? EXREyeStatus::Stale : EXREyeStatus::Valid;
	}
	
	/** Count a blink when an eye goes to Shut. NoData frames are skipped, so a dropout mid-blink isn't counted twice. */
	void CountBlink(EXREyeStatus Now, EXREyeStatus& Prev, int32& Count)
	{
		if (Now == EXREyeStatus::NoData)
		{
			return;
		}
		if (Now == EXREyeStatus::Shut && Prev != EXREyeStatus::Shut)
		{
			++Count;
		}
		Prev = Now;
	}
}

UXREyeReaderComponent::UXREyeReaderComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

bool UXREyeReaderComponent::IsTracking() const
{
	const UAndroidXREyeTrackingSubsystem* Sub = GetEyeSubsystem();
	return Sub && Sub->IsTracking();
}

void UXREyeReaderComponent::BeginPlay()
{
	Super::BeginPlay();
	StartTime = FPlatformTime::Seconds();

	UAndroidXREyeTrackingSubsystem* Sub = GetEyeSubsystem();
	if (!Sub)
	{
		UE_LOG(LogTemp, Warning, TEXT("XREyeReader: Android XR eye-tracking subsystem not available"));
		return;
	}

	Sub->SetEyeTrackingMode(bFineMode);
	if (!IsXRActive())
	{
		UE_LOG(LogTemp, Log, TEXT("XREyeReader: no XR session, eye tracking not started (logging NoData)"));
		return;
	}
	if (bAutoStartTracking && !Sub->IsTracking())
	{
		Sub->StartTracking();
		bStartedTracking = true;
	}	
}

void UXREyeReaderComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bStartedTracking)
	{
		if (UAndroidXREyeTrackingSubsystem* Sub = GetEyeSubsystem())
		{
			Sub->StopTracking();
		}
		bStartedTracking = false;
	}
	Super::EndPlay(EndPlayReason);
}

void UXREyeReaderComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	FXREyeSample S;
	S.Timestamp   = FPlatformTime::Seconds() - StartTime;
	S.FrameNumber = static_cast<int64>(GFrameCounter);

	// Fresh data or nothing: if the source fails this frame, both eyes are NoData (never last frame's values).
	UAndroidXREyeTrackingSubsystem* Sub = GetEyeSubsystem();
	FAndroidXREyes E;
	if (!IsXRActive() || !Sub || !Sub->IsTracking() || !Sub->GetTrackedData(E) || E.Eyes.Num() < 2)
	{
		S.Left.BlinkCount = LeftBlinks;
		S.Right.BlinkCount = RightBlinks;
		Latest = S;
		return;
	}

	const uint8 ModeBits = static_cast<uint8>(E.Mode);   // bit 0 = right, bit 1 = left
	S.TrackingMode = ToMode(E.Mode);

	ConvertEye(E.Eyes[static_cast<int32>(EAndroidXREyeIndex::Left)],  (ModeBits & 2) != 0,
		StaleFrameThreshold, S.Left,  PrevLeft,  RepeatLeft);
	ConvertEye(E.Eyes[static_cast<int32>(EAndroidXREyeIndex::Right)], (ModeBits & 1) != 0,
		StaleFrameThreshold, S.Right, PrevRight, RepeatRight);

	CountBlink(S.Left.Status,  PrevLeftStatus,  LeftBlinks);
	CountBlink(S.Right.Status, PrevRightStatus, RightBlinks);
	S.Left.BlinkCount  = LeftBlinks;
	S.Right.BlinkCount = RightBlinks;
	Latest = S;
}
