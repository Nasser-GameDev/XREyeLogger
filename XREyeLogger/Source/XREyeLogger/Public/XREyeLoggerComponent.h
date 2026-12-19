// Copyright 2026 Naser Alhouti and Shadan Altouq. Licensed under the Apache License, Version 2.0.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "XREyeTypes.h"
#include "XREyeLoggerComponent.generated.h"

class UXREyeReaderComponent;

/**
 * Writes the reader's samples to a CSV file at a fixed period T, using a drift-corrected schedule
 * (t[k+1] = t[k] + T) and flushing every row so a crash loses at most the row being written.
 */
UCLASS(ClassGroup = (XREyeLogger), meta = (BlueprintSpawnableComponent))
class XREYELOGGER_API UXREyeLoggerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UXREyeLoggerComponent();

	/** Sampling period T in seconds (0.125 s = 8 Hz). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "XREyeLogger", meta = (ClampMin = "0.005", Units = "s"))
	float SamplePeriod = 0.125f;

	/** Start logging automatically at BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "XREyeLogger")
	bool bAutoStart = true;

	/** Start of the CSV file name; the date and time are added, e.g. XREyeLog_20261217_130500.csv */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "XREyeLogger" , meta = (DisplayName = "File Name"))
	FString FileNamePrefix = TEXT("XREyeLog");

    /** Folder for CSV files, inside the project's Saved folder (e.g. TestOutput). Leave empty for Saved/XREyeLogs; a full path is used as is. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "XREyeLogger" , meta = (DisplayName = "Output Folder"))
	FString OutputDirectory;

	UFUNCTION(BlueprintCallable, Category = "XREyeLogger")
	bool StartLogging();

	UFUNCTION(BlueprintCallable, Category = "XREyeLogger")
	void StopLogging();

	/** Seconds since the current file was opened (0 when not logging). */
	UFUNCTION(BlueprintPure, Category = "XREyeLogger")
	double GetElapsedSeconds() const;

	/** Use a specific reader (otherwise the first one on the same actor is used). */
	UFUNCTION(BlueprintCallable, Category = "XREyeLogger")
	void SetReader(UXREyeReaderComponent* InReader);

	/** Register an object implementing XREyeLogExtension. Components on the same actor are found automatically. */
	UFUNCTION(BlueprintCallable, Category = "XREyeLogger")
	void AddExtension(UObject* Extension);

	UFUNCTION(BlueprintPure, Category = "XREyeLogger")
	bool IsLogging() const { return File.IsValid(); }

	/** Absolute path of the current file (on the headset, the real Android path). */
	UFUNCTION(BlueprintPure, Category = "XREyeLogger")
	FString GetCurrentFilePath() const { return CurrentFilePath; }

	UFUNCTION(BlueprintPure, Category = "XREyeLogger")
	int64 GetRowsWritten() const { return RowsWritten; }

	/** Times the schedule had to jump ahead after a hitch or pause (no burst of catch-up rows). */
	UFUNCTION(BlueprintPure, Category = "XREyeLogger")
	int32 GetResyncCount() const { return ResyncCount; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

private:
	void WriteLine(const FString& Line);
	void WriteRow(double Now, double Scheduled);
	void HandleEnterBackground();
	void HandleTerminate();
	FDelegateHandle BackgroundHandle, TerminateHandle;

	UPROPERTY()
	TObjectPtr<UXREyeReaderComponent> Reader;

	UPROPERTY()
	TArray<TObjectPtr<UObject>> Extensions;

	TArray<int32> ExtensionColumnCounts;   // columns per extension, fixed when the file opens

	TUniquePtr<IFileHandle> File;
	FString CurrentFilePath;
	double StartTime = 0.0;
	double NextDue = 0.0;
	int64 RowsWritten = 0;
	int32 ResyncCount = 0;
};
