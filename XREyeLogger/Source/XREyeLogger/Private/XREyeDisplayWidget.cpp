// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#include "XREyeDisplayWidget.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/SceneComponent.h"
#include "XREyeReaderComponent.h"
#include "XREyeLoggerComponent.h"
#include "Misc/DateTime.h"

namespace
{
	const FLinearColor Green(0.20f, 0.90f, 0.30f);
	const FLinearColor Red(0.95f, 0.20f, 0.20f);

	void SetRow(UTextBlock* Text, const FString& Value, const FLinearColor* Color = nullptr)
	{
		if (!Text)
		{
			return;
		}
		Text->SetText(FText::FromString(Value));
		if (Color)
		{
			Text->SetColorAndOpacity(FSlateColor(*Color));
		}
	}

	FString OriginText(const FVector& V)
	{
		return FString::Printf(TEXT("X = %.1f  Y = %.1f  Z = %.1f"), V.X, V.Y, V.Z);
	}

	/** Yaw/pitch of a world-space direction, relative to the head; letters give the direction. */
	FString AngleText(const FVector& WorldDir, const USceneComponent* Head)
	{
		// Express the direction in the head's frame (X forward, Y right, Z up); world frame if no head.
		const FVector D = Head ? Head->GetComponentQuat().UnrotateVector(WorldDir) : WorldDir;

		const double Yaw   = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));                 // + right
		const double Pitch = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(D.Z, -1.0, 1.0))); // + up

		return FString::Printf(TEXT("Yaw %.1f\u00B0 %s   Pitch %.1f\u00B0 %s"),
			FMath::Abs(Yaw),   Yaw   >= 0.0 ? TEXT("R") : TEXT("L"),
			FMath::Abs(Pitch), Pitch >= 0.0 ? TEXT("U") : TEXT("D"));
	}

	void SetEyeRows(UTextBlock* State, UTextBlock* Origin, UTextBlock* Angle,
		const FXREyeData& Eye, const USceneComponent* Head)
	{
		const FLinearColor C = UXREyeDisplayWidget::GetStatusColor(Eye.Status);
		SetRow(State, FString::Printf(TEXT("%s   (blinks %d)"), XREyeStatusToString(Eye.Status), Eye.BlinkCount), &C);

		const bool bValid = (Eye.Status == EXREyeStatus::Valid);
		SetRow(Origin, bValid ? OriginText(Eye.Origin)          : FString(TEXT("-")));
		SetRow(Angle,  bValid ? AngleText(Eye.Direction, Head)  : FString(TEXT("-")));
	}
}

void UXREyeDisplayWidget::BindTo(UXREyeReaderComponent* InReader, UXREyeLoggerComponent* InLogger)
{
	Reader = InReader;
	Logger = InLogger;
}

void UXREyeDisplayWidget::SetHeadReference(USceneComponent* InHead)
{
	HeadReference = InHead;
}

FLinearColor UXREyeDisplayWidget::GetStatusColor(EXREyeStatus Status)
{
	switch (Status)
	{
	case EXREyeStatus::Valid:   return FLinearColor(0.20f, 0.90f, 0.30f);
	case EXREyeStatus::Shut:    return FLinearColor(1.00f, 0.85f, 0.10f);
	case EXREyeStatus::Stale:   return FLinearColor(1.00f, 0.50f, 0.00f);
	case EXREyeStatus::Invalid: return FLinearColor(0.95f, 0.20f, 0.20f);
	default:                    return FLinearColor(0.60f, 0.60f, 0.60f);
	}
}

void UXREyeDisplayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!Reader)
	{
		SetRow(StatusText, TEXT("No XREye Reader"), &Red);
		return;
	}

	// One read per frame; every row of the panel comes from this same sample.
	const FXREyeSample S = Reader->GetLatestSample();

	const bool bTracking = Reader->IsTracking() && S.TrackingMode != EXREyeTrackingMode::NotTracking;
	SetRow(StatusText, bTracking ? TEXT("Tracking") : TEXT("Not Tracking"), bTracking ? &Green : &Red);
	if (StatusIcon)
	{
		StatusIcon->SetColorAndOpacity(bTracking ? Green : Red);
	}

	SetEyeRows(LeftStateText,  LeftOriginText,  LeftAngleText,  S.Left,  HeadReference);
	SetEyeRows(RightStateText, RightOriginText, RightAngleText, S.Right, HeadReference);

	const bool bLogging = Logger && Logger->IsLogging();
	if (bLogging)
	{
		const int32 Secs = static_cast<int32>(Logger->GetElapsedSeconds());
		SetRow(LoggingText, FString::Printf(TEXT("REC  %02d:%02d  (%lld rows)"),
			Secs / 60, Secs % 60, Logger->GetRowsWritten()));
		SetRow(LoggingDetailText, FString::Printf(TEXT("T = %.3f s   resyncs %d"),
			Logger->SamplePeriod, Logger->GetResyncCount()));
	}
	else
	{
		SetRow(LoggingText, TEXT("Not logging"));
		SetRow(LoggingDetailText, TEXT(""));
	}
	if (RecordingIcon)
	{
		RecordingIcon->SetColorAndOpacity(bLogging ? Red : FLinearColor(0.4f, 0.4f, 0.4f));
	}
	SetRow(TimeText, FDateTime::Now().ToString(TEXT("%H:%M:%S.%s")));
	OnSampleUpdated(S);
}
