// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "XREyeDisplayComponent.generated.h"

/**
 * World-space panel that shows an XREyeDisplayWidget in the headset. Attach it to the camera,
 * set Widget Class to your Widget Blueprint, and it binds itself to the actor's reader and logger.
 * The component it is attached to (the camera) defines "straight ahead" for the gaze angles.
 */
UCLASS(ClassGroup = (XREyeLogger), meta = (BlueprintSpawnableComponent))
class XREYELOGGER_API UXREyeDisplayComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UXREyeDisplayComponent();
	/** Turn on passthrough (OpenXR alpha-blend mode) at BeginPlay, so the room shows wherever the scene draws nothing. Needs the passthrough lines in DefaultEngine.ini. Untick for a fully virtual scene. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "XREye|Display")
	bool bEnablePassthrough = true;
protected:
	virtual void BeginPlay() override;
};
