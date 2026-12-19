// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#include "XREyeLoggerComponent.h"
#include "XREyeReaderComponent.h"
#include "XREyeLogExtension.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"
#include "GameFramework/Actor.h"
#include "Misc/CoreDelegates.h"

namespace
{
	/** Status, then origin and direction only when Valid (empty cells otherwise). */
	void AppendEye(FString& Line, const FXREyeData& Eye)
	{
		Line += TEXT(",");
		Line += XREyeStatusToString(Eye.Status);
		if (Eye.Status == EXREyeStatus::Valid)
		{
			Line += FString::Printf(TEXT(",%.3f,%.3f,%.3f,%.5f,%.5f,%.5f"),
				Eye.Origin.X, Eye.Origin.Y, Eye.Origin.Z,
				Eye.Direction.X, Eye.Direction.Y, Eye.Direction.Z);
		}
		else
		{
			Line += TEXT(",,,,,,");
		}
	}

	/** Quote a cell if it contains a comma, quote or newline, so Excel reads it as one cell. */
	FString CsvEscape(const FString& In)
	{
		if (In.Contains(TEXT(",")) || In.Contains(TEXT("\"")) || In.Contains(TEXT("\n")))
		{
			return TEXT("\"") + In.Replace(TEXT("\""), TEXT("\"\"")) + TEXT("\"");
		}
		return In;
	}
}

UXREyeLoggerComponent::UXREyeLoggerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UXREyeLoggerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!Reader)
	{
		if (AActor* Owner = GetOwner())
		{
			SetReader(Owner->FindComponentByClass<UXREyeReaderComponent>());
		}
	}
	if (!Reader)
	{
		UE_LOG(LogTemp, Warning, TEXT("XREyeLogger: no XREye Reader on %s"), *GetNameSafe(GetOwner()));
	}

	if (bAutoStart)
	{
		StartLogging();
	}
	// Listen for the app being paused or closed by the system
   BackgroundHandle = FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this, &UXREyeLoggerComponent::HandleEnterBackground);
	TerminateHandle  = FCoreDelegates::GetApplicationWillTerminateDelegate().AddUObject(this, &UXREyeLoggerComponent::HandleTerminate);
}

void UXREyeLoggerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(BackgroundHandle);
	FCoreDelegates::GetApplicationWillTerminateDelegate().Remove(TerminateHandle);
	StopLogging();
	Super::EndPlay(EndPlayReason);
}

void UXREyeLoggerComponent::SetReader(UXREyeReaderComponent* InReader)
{
	if (Reader)
	{
		RemoveTickPrerequisiteComponent(Reader);
	}
	Reader = InReader;
	if (Reader)
	{
		AddTickPrerequisiteComponent(Reader);   // log only after the reader has updated this frame
	}
}

void UXREyeLoggerComponent::AddExtension(UObject* Extension)
{
	if (!Extension || !Extension->GetClass()->ImplementsInterface(UXREyeLogExtension::StaticClass()))
	{
		UE_LOG(LogTemp, Warning, TEXT("XREyeLogger: AddExtension ignored (object does not implement XREyeLogExtension)"));
		return;
	}
	if (IsLogging())
	{
		UE_LOG(LogTemp, Warning, TEXT("XREyeLogger: extension added while logging; its columns start with the next file"));
	}
	Extensions.AddUnique(Extension);
}

bool UXREyeLoggerComponent::StartLogging()
{
	if (IsLogging())
	{
		return true;
	}
	if (!Reader)
	{
		UE_LOG(LogTemp, Warning, TEXT("XREyeLogger: cannot start, no reader"));
		return false;
	}

	// Open the file
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	// Empty: Saved/XREyeLogs. Relative name: a folder inside Saved. Absolute path: used as is.
	FString Dir;
	if (OutputDirectory.IsEmpty())
	{
		// Nothing entered: default folder
		Dir = FPaths::ProjectSavedDir() / TEXT("XREyeLogs");
	}
	else if (FPaths::IsRelative(OutputDirectory))
	{
		// A folder name such as TestOutput: put it inside Saved
		Dir = FPaths::ProjectSavedDir() / OutputDirectory;
	}
	else
	{
		// A full path such as C:/Data: use it as is
		Dir = OutputDirectory;
	}

	PlatformFile.CreateDirectoryTree(*Dir);

	const FString Name = FString::Printf(TEXT("%s_%s.csv"),
		*FileNamePrefix, *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	const FString Path = Dir / Name;

	File.Reset(PlatformFile.OpenWrite(*Path, /*bAppend*/ false, /*bAllowRead*/ true));
	if (!File)
	{
		UE_LOG(LogTemp, Error, TEXT("XREyeLogger: could not open %s"), *Path);
		return false;
	}
	CurrentFilePath = IFileManager::Get().ConvertToAbsolutePathForExternalAppForWrite(*Path);

	// Find extensions on the same actor
	if (AActor* Owner = GetOwner())
	{
		for (UActorComponent* Comp : Owner->GetComponents())
		{
			if (Comp && Comp->GetClass()->ImplementsInterface(UXREyeLogExtension::StaticClass()))
			{
				Extensions.AddUnique(Comp);
			}
		}
	}

	// Header row
	FString Header =
		TEXT("Time,ElapsedSec,ScheduledSec,Frame,TrackingMode,LeftBlinkCount,RightBlinkCount,")
		TEXT("LeftStatus,LeftOriginX,LeftOriginY,LeftOriginZ,LeftDirX,LeftDirY,LeftDirZ,")
		TEXT("RightStatus,RightOriginX,RightOriginY,RightOriginZ,RightDirX,RightDirY,RightDirZ");

	ExtensionColumnCounts.Reset();
	for (const TObjectPtr<UObject>& Ext : Extensions)
	{
		TArray<FString> Cols;
		if (IsValid(Ext))
		{
			Cols = IXREyeLogExtension::Execute_GetExtraColumnHeaders(Ext.Get());
		}
		ExtensionColumnCounts.Add(Cols.Num());
		for (const FString& Col : Cols)
		{
			Header += TEXT(",");
			Header += CsvEscape(Col);
		}
	}
	WriteLine(Header);

	// Schedule: first row now, then every T
	StartTime   = FPlatformTime::Seconds();
	NextDue     = StartTime;
	RowsWritten = 0;
	ResyncCount = 0;

	UE_LOG(LogTemp, Log, TEXT("XREyeLogger: logging to %s (T = %.3f s)"), *CurrentFilePath, SamplePeriod);
	return true;
}

void UXREyeLoggerComponent::StopLogging()
{
	if (File)
	{
		File->Flush(true);
		File.Reset();
		UE_LOG(LogTemp, Log, TEXT("XREyeLogger: closed %s (%lld rows, %d resyncs)"),
			*CurrentFilePath, RowsWritten, ResyncCount);
	}
}

double UXREyeLoggerComponent::GetElapsedSeconds() const
{
	return IsLogging() ? FPlatformTime::Seconds() - StartTime : 0.0;
}

void UXREyeLoggerComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsLogging() || !Reader)
	{
		return;
	}

	const double Now = FPlatformTime::Seconds();
	if (Now < NextDue)
	{
		return;
	}

	WriteRow(Now, NextDue);

	// Drift correction: the next target comes from the previous target, not from "now".
	NextDue += FMath::Max(static_cast<double>(SamplePeriod), 0.005);

	// Hitch or pause longer than one period: jump ahead instead of writing a burst of catch-up rows.
	if (NextDue <= Now)
	{
		NextDue = Now + SamplePeriod;
		++ResyncCount;
	}
}

void UXREyeLoggerComponent::WriteRow(double Now, double Scheduled)
{
	const FXREyeSample S = Reader->GetLatestSample();

	FString Line = FDateTime::Now().ToString(TEXT("%H:%M:%S.%s"));
	Line += FString::Printf(TEXT(",%.4f,%.4f,%lld,%s,%d,%d"),
		Now - StartTime, Scheduled - StartTime, S.FrameNumber,
		XREyeTrackingModeToString(S.TrackingMode),
		S.Left.BlinkCount, S.Right.BlinkCount);

	AppendEye(Line, S.Left);
	AppendEye(Line, S.Right);

	// Extension columns (only extensions that were present when the file opened)
	for (int32 i = 0; i < ExtensionColumnCounts.Num() && i < Extensions.Num(); ++i)
	{
		TArray<FString> Values;
		if (IsValid(Extensions[i]))
		{
			Values = IXREyeLogExtension::Execute_GetExtraColumnValues(Extensions[i].Get(), S);
		}
		Values.SetNum(ExtensionColumnCounts[i]);   // pad or trim to match the header
		for (const FString& V : Values)
		{
			Line += TEXT(",");
			Line += CsvEscape(V);
		}
	}

	WriteLine(Line);
	++RowsWritten;
}

void UXREyeLoggerComponent::WriteLine(const FString& Line)
{
	if (!File)
	{
		return;
	}
	const FString WithNewline = Line + TEXT("\r\n");
	FTCHARToUTF8 Utf8(*WithNewline);
	File->Write(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
	File->Flush();   // every row reaches the OS immediately: a crash loses at most this row
}

void UXREyeLoggerComponent::HandleEnterBackground()
{
	// App paused (headset off, Home button): force every row written so far onto storage.
	if (File)
	{
		File->Flush(true);
	}
}

void UXREyeLoggerComponent::HandleTerminate()
{
	// App being closed by the system: close the file properly if we get the chance.
	StopLogging();
}
