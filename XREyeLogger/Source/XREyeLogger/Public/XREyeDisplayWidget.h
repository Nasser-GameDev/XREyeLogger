// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "XREyeTypes.h"
#include "XREyeDisplayWidget.generated.h"

class UTextBlock;
class UImage;
class USceneComponent;
class UXREyeReaderComponent;
class UXREyeLoggerComponent;

/**
 * In-headset diagnostic display. Make a Widget Blueprint with this as its parent. Any of the
 * named widgets below that exist in the Blueprint are filled every frame; the rest are ignored.
 * Gaze is shown as yaw/pitch relative to the head (positive yaw = right, positive pitch = up).
 */
UCLASS(Abstract)
class XREYELOGGER_API UXREyeDisplayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Connect the display to a reader and (optionally) a logger. Done automatically by XREye Display. */
	UFUNCTION(BlueprintCallable, Category = "XREyeLogger")
	void BindTo(UXREyeReaderComponent* InReader, UXREyeLoggerComponent* InLogger);

	/** Component whose rotation defines "straight ahead" for the gaze angles (normally the camera). */
	UFUNCTION(BlueprintCallable, Category = "XREyeLogger")
	void SetHeadReference(USceneComponent* InHead);

	/** Green = Valid, yellow = Shut, orange = Stale, red = Invalid, grey = NoData. */
	UFUNCTION(BlueprintPure, Category = "XREyeLogger")
	static FLinearColor GetStatusColor(EXREyeStatus Status);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Called every frame with the latest sample, for extra visuals made in Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "XREyeLogger")
	void OnSampleUpdated(const FXREyeSample& Sample);

	// Tracking row: "Tracking" / "Not Tracking", with an icon tinted green or red
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> StatusText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage>     StatusIcon;

	// Wall-clock time, same format as the CSV Time column (hh:mm:ss.mmm)
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TimeText;

	// Per-eye state rows: Valid / Shut / Stale / Invalid / NoData, with blink count
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LeftStateText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RightStateText;

	// Gaze origin (X/Y/Z, cm) and gaze angle (yaw/pitch relative to the head); "-" unless Valid
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LeftOriginText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LeftAngleText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RightOriginText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RightAngleText;

	// Logger row: REC, recording time, rows, T, resyncs
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LoggingText;
	// Footer: red dot while recording, and T / resyncs on the right
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage>     RecordingIcon;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LoggingDetailText;

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	TObjectPtr<UXREyeReaderComponent> Reader;

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	TObjectPtr<UXREyeLoggerComponent> Logger;
	

	UPROPERTY(BlueprintReadOnly, Category = "XREyeLogger")
	TObjectPtr<USceneComponent> HeadReference;
};
