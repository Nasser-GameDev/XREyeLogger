// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#include "XREyeTypes.h"

const TCHAR* XREyeStatusToString(EXREyeStatus Status)
{
	switch (Status)
	{
	case EXREyeStatus::Valid:   return TEXT("Valid");
	case EXREyeStatus::Shut:    return TEXT("Shut");
	case EXREyeStatus::Stale:   return TEXT("Stale");
	case EXREyeStatus::Invalid: return TEXT("Invalid");
	default:                    return TEXT("NoData");
	}
}

const TCHAR* XREyeTrackingModeToString(EXREyeTrackingMode Mode)
{
	switch (Mode)
	{
	case EXREyeTrackingMode::Both:  return TEXT("Both");
	case EXREyeTrackingMode::Left:  return TEXT("Left");
	case EXREyeTrackingMode::Right: return TEXT("Right");
	default:                        return TEXT("NotTracking");
	}
}
