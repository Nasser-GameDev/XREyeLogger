// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#include "XREyeDisplayComponent.h"
#include "XREyeDisplayWidget.h"
#include "XREyeReaderComponent.h"
#include "XREyeLoggerComponent.h"
#include "GameFramework/Actor.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Engine.h"
#include "IXRTrackingSystem.h"
#include "OpenXRBlueprintFunctionLibrary.h"
UXREyeDisplayComponent::UXREyeDisplayComponent()
{
	// Use the plugin's own panel by default; other widgets can still be picked in Detail Panel.
	static ConstructorHelpers::FClassFinder<UUserWidget> DefaultPanel(TEXT("/XREyeLogger/WBP_XREyeDisplay"));
	if (DefaultPanel.Succeeded())
	{
		SetWidgetClass(DefaultPanel.Class);
	}
	SetWidgetSpace(EWidgetSpace::World);
	SetRelativeLocation(FVector(35.f, -12.f, 13.f));    // upper left of view, about 19 deg left and 19 deg up	
        SetRelativeRotation(FRotator(-19.f, 161.f, 0.f));     // face the wearer
	SetRelativeScale3D(FVector(0.045f));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetDrawAtDesiredSize(true); // canvas matches the widget's size, no empty space below
}

void UXREyeDisplayComponent::BeginPlay()
{
	Super::BeginPlay();   // creates the widget
	// Passthrough: only when a headset session is running (skips the editor without a headset)
	
	if (bEnablePassthrough && GEngine && GEngine->XRSystem.IsValid() && GEngine->XRSystem->IsHeadTrackingAllowed())
	{
		UOpenXRBlueprintFunctionLibrary::SetEnvironmentBlendMode(3); // 3 = XR_ENVIRONMENT_BLEND_MODE_ALPHA_BLEND
	}

	UXREyeDisplayWidget* DisplayWidget = Cast<UXREyeDisplayWidget>(GetUserWidgetObject());
	if (!DisplayWidget)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("XREyeDisplay: set Widget Class to a Widget Blueprint whose parent is XREyeDisplayWidget"));
		return;
	}

	AActor* Owner = GetOwner();
	DisplayWidget->BindTo(
		Owner ? Owner->FindComponentByClass<UXREyeReaderComponent>() : nullptr,
		Owner ? Owner->FindComponentByClass<UXREyeLoggerComponent>() : nullptr);

	// The camera this panel is attached to defines "straight ahead" for the gaze angles.
	DisplayWidget->SetHeadReference(GetAttachParent());
}
