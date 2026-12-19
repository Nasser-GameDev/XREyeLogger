# XREyeLogger

Eye-tracking logger and in-headset display for **Unreal Engine 5.6** on **Android XR** (tested on the Samsung Galaxy XR).

> This project accompanies the paper *"Real-Time Instrumentation System for Eye Tracking in Android XR"*, accepted for presentation at **AROB 2027**, the 32nd International Symposium on Artificial Life and Robotics (19–22 January 2027, Beppu, Japan). See [Citation](#citation).

XREyeLogger reads per-eye gaze from Google's Android XR eye-tracking plugin, checks each sample for validity, writes it to a CSV file at a fixed rate you choose, and shows the live values on a small panel in the headset. Add three components to your pawn and it works. No Blueprint nodes are needed.

![XREye Display panel](Docs/hud.png)

> **Status:** 0.1.0 (beta)

---

## Features

- **Validity-gated samples.** Each eye gets a status on every frame: `Valid`, `Shut`, `Invalid`, `Stale` (frozen stream) or `NoData` (no headset or no data). Gaze values are written only when the eye is `Valid`, so frozen or invalid data never looks like real gaze.
- **Fixed-rate logging with no drift.** Samples are scheduled at fixed target times (t<sub>k+1</sub> = t<sub>k</sub> + T), so timing error doesn't build up over a long session. The period *T* can be set (default 0.125 s = 8 Hz).
- **Crash-resilient.** Every row is flushed as soon as it's written. The file is flushed when the app goes to the background and closed when the app quits.
- **Blink counts** for each eye.
- **In-headset display.** A world-space panel shows tracking status, per-eye state, gaze origin, head-relative gaze angles, the time, and recording status. It updates every frame from the same data the logger writes.
- **Extensible.** Add your own CSV columns (for example, a classifier's output) with the `XREyeLogExtension` interface.
- **Safe on PC.** With no headset connected, the plugin doesn't start eye tracking (which avoids a crash in the eye-tracking API) and logs `NoData` instead, so you can test in the editor.

---

## Requirements

| | |
|---|---|
| Engine | Unreal Engine **5.6** |
| Platform | Android XR (Samsung Galaxy XR). The editor (Win64) works for testing without a headset. |
| Plugins | **OpenXR** (built into Unreal) and Google's **[Android XR Extensions for Unreal](https://github.com/android-xr/android-xr-unreal-vendor-plugin)**, from which you need **Android XR** (`AndroidXR`), **Android XR Eye Tracking** (`AndroidXREyeTracking`) and **Hand Interaction** (`HandInteraction`, `HandInteractionInputDevice`). Install Google's plugin first. |
| Project | A Blueprint or C++ project, with **Visual Studio 2022** (*Game development with C++* workload) installed so Unreal can compile the plugins. Tested with a Blueprint-only VR Template project: Unreal compiled the plugins and packaged for Android without adding a C++ class. |

---

## Installation

> **Keep the project path short (Windows).** Unreal's build and Android packaging create deeply nested files under `Intermediate/`, and Windows limits paths to 260 characters by default. A project deep in your folders (for example, inside `Documents\...\Unreal Projects\...`) can fail to build or package with "path too long" or "cannot open file" errors. Put the project near the root of a drive, such as `C:\UEProjects\MyProject`, and keep the plugin folder name as `XREyeLogger`.

1. **Install Visual Studio 2022** with the *Game development with C++* workload. Unreal uses it to compile XREyeLogger and Google's plugins from source. Your project can be a Blueprint project: you don't need to add a C++ class. (Only if Unreal later says the project *"could not be compiled"*, see [Troubleshooting](#troubleshooting).)
2. **Install Google's Android XR plugin, in a version that matches your engine.** XREyeLogger v0.1.0 was built and tested with **version 1.0.0** (September 2026 release) of Google's [Android XR Extensions for Unreal](https://github.com/android-xr/android-xr-unreal-vendor-plugin) on **UE 5.6** (its folders include `AndroidXRDeviceAnchorPersistence` and `AndroidXRGlobalPassthroughDimming`). Newer releases rename and add plugins and may target a newer engine, so on UE 5.6 use that release (see the repository's **Releases** / tags) rather than the latest `main`.
   - Google's repository also contains sample projects with their own copy of the plugin, so **don't clone the repository into your `Plugins` folder**: Unreal would find the plugin twice and fail to build. Download or clone it somewhere else (for example `C:\Temp\android-xr-unreal-vendor-plugin`).
   - Copy the folders inside its `Plugins/` folder (`AndroidXR`, `AndroidXREyeTracking`, and the other `AndroidXR…` and `HandInteraction…` folders) into your project's `Plugins` folder, creating it if needed. Four of them are **required**: **`AndroidXR`**, **`AndroidXREyeTracking`**, **`HandInteraction`** and **`HandInteractionInputDevice`**. The others are optional.
   - **Quickest way: download only the four required folders with git.** Open a terminal in your project's `Plugins` folder (create it first if needed). The commands make a temporary clone *next to* `Plugins`, download only the four folders, move them into `Plugins`, then delete the temporary clone, so Google's sample projects never end up in your project.

     **Command Prompt:**

     First, go to your project's `Plugins` folder (change the path to your project):
     ```bat
     cd /d "C:\UEProjects\MyProject\Plugins"
     ```

     Then, from inside `Plugins`, run these four commands. You can paste them one at a time or all at once:
     ```bat
     git clone --depth 1 --filter=blob:none --sparse https://github.com/android-xr/android-xr-unreal-vendor-plugin.git ..\_axr_temp
     git -C ..\_axr_temp sparse-checkout set Plugins/AndroidXR Plugins/AndroidXREyeTracking Plugins/HandInteraction Plugins/HandInteractionInputDevice
     for /d %d in (..\_axr_temp\Plugins\*) do move "%d" .
     rmdir /s /q ..\_axr_temp
     ```

     **Git Bash / MSYS:**

     First, go to your project's `Plugins` folder:
     ```bash
     cd "C:/UEProjects/MyProject/Plugins"
     ```

     Then, from inside `Plugins`:
     ```bash
     git clone --depth 1 --filter=blob:none --sparse https://github.com/android-xr/android-xr-unreal-vendor-plugin.git ../_axr_temp
     git -C ../_axr_temp sparse-checkout set Plugins/AndroidXR Plugins/AndroidXREyeTracking Plugins/HandInteraction Plugins/HandInteractionInputDevice
     mv ../_axr_temp/Plugins/* .
     rm -rf ../_axr_temp
     ```

     The temporary clone `_axr_temp` is created next to `Plugins` (in your project folder), not inside it, and the last command deletes it. Use Command Prompt or Git Bash; the Command Prompt lines don't work in PowerShell.

     Afterwards, `Plugins` should contain `AndroidXR`, `AndroidXREyeTracking`, `HandInteraction` and `HandInteractionInputDevice`. These commands take the latest version on `main`. To get the tested **1.0.0** release instead, add `--branch <tag>` to the `git clone` line, using the tag name shown on the repository's **Releases** page. If `sparse-checkout set` reports a missing folder, that version names it differently; check the folder names on GitHub for that tag.
   - **Why Hand Interaction?** The Galaxy XR is used with your hands. Without Google's Hand Interaction plugin the app has no hand input set up for the headset, and it crashes about a second after launch with *"Failed to wait on acquired swapchain image"*. XREyeLogger doesn't use hand data itself, but it lists Hand Interaction as a dependency so the plugin is always turned on and the app runs.
   - The first build compiles every plugin you add. On a PC with limited memory, compiling all of Google's plugins at once can fail with "paging file is too small" (see [Troubleshooting](#troubleshooting)). Start with the four required folders and `XREyeLogger`, then add the others a few at a time; each later build compiles only the new ones. If you already have Google's plugins compiled for the same engine version in another project, you can copy those folders *including* their `Binaries`, and they won't need to be compiled again.
3. **Install XREyeLogger** into the same `Plugins` folder. Either:

   - **With git:** in the terminal, still inside your project's `Plugins` folder, run:

     **Command Prompt:**
     ```bat
     git clone --depth 1 https://github.com/Nasser-GameDev/XREyeLogger.git ..\_xrel_temp
     move ..\_xrel_temp\XREyeLogger .
     rmdir /s /q ..\_xrel_temp
     ```

     **Git Bash / MSYS:**
     ```bash
     git clone --depth 1 https://github.com/Nasser-GameDev/XREyeLogger.git ../_xrel_temp
     mv ../_xrel_temp/XREyeLogger .
     rm -rf ../_xrel_temp
     ```

     As with Google's plugins, the clone goes to a temporary folder next to `Plugins`, only the plugin folder is moved in, and the temporary folder is deleted.

   - **Without git:** on [github.com/Nasser-GameDev/XREyeLogger](https://github.com/Nasser-GameDev/XREyeLogger), click **Code → Download ZIP**, unzip it, and copy the inner `XREyeLogger` folder (the one containing `XREyeLogger.uplugin`) into `Plugins`.

   Afterwards `Plugins` should look like this:
   ```
   YourProject/
   └── Plugins/
       ├── AndroidXR/                  ┐
       ├── AndroidXREyeTracking/       │ Google's plugins (required)
       ├── HandInteraction/            │
       ├── HandInteractionInputDevice/ ┘
       ├── AndroidXR... (others)         Google's plugins (optional)
       └── XREyeLogger/
           ├── XREyeLogger.uplugin
           ├── Content/
           ├── Resources/
           └── Source/
   ```
4. Open the project. Unreal lists the missing modules (`AndroidXR…`, `AndroidXREyeTracking`, `HandInteraction…` and `XREyeLogger`) and asks to rebuild them: click **Yes**. If it says the project "could not be compiled", see [Troubleshooting](#troubleshooting).

   > If a second message says *"Engine modules are out of date, and cannot be compiled while the engine is running"*, click **OK**, open the project again and click **Yes** once more; the second time it opens normally. Closing any other open Unreal Editor first can avoid this.
5. Check **Edit → Plugins**: **XREyeLogger**, **Android XR**, **Android XR Eye Tracking**, **Hand Interaction** and **Hand Interaction Input Device** should all be ticked. You don't need to tick them yourself: XREyeLogger lists the four Google plugins as dependencies, so Unreal turns them on with it.

   > Google's plugins are off by default (`"EnabledByDefault": false`); it's XREyeLogger's dependencies that enable them. If one is unticked, tick it and restart the editor.

---

## Quick start

1. Open your VR pawn Blueprint. In the VR Template it is `VRPawn`, in the Content Browser under **All → Content → VRTemplate → Blueprints** (`/Game/VRTemplate/Blueprints/VRPawn`). Double-click it to open it.
2. Click **+ Add** and add:
   - **XREye Reader**: reads gaze from Android XR.
   - **XREye Logger**: writes the CSV.
3. Select the pawn's **Camera**, click **+ Add**, and add **XREye Display**. It must be a child of the camera.
4. **Compile** and **Save**. Press **Play** to test in the editor: the panel shows *Not Tracking* and *NoData*, and a CSV is written.
5. **Before packaging, apply the [Android XR project settings](#android-xr-project-settings).** This step is required: without it the app builds and installs but crashes about a second after launch with *"Failed to wait on acquired swapchain image"*, even with Hand Interaction enabled (it is packaged for Meta Quest and targets the wrong SDK). To see the room, also follow [Passthrough](#passthrough-optional): the alpha lines and an empty level set as the Game Default Map (XREye Display turns passthrough on by itself). Then close and reopen the editor, package for Android and install on the headset. On first launch, **allow the eye-tracking permission**.

> **Note:** A new VR Template project does not have these settings. Check `Config/DefaultEngine.ini` even if the project already runs in the editor; the editor does not use them, so problems only show up on the headset.

The display uses the plugin's own panel (`WBP_XREyeDisplay`) by default and finds the reader and logger on the same actor automatically.

---

## Components

### XREye Reader

Reads both eyes from Google's Android XR eye-tracking subsystem every frame. It's the only class that calls Google's API.

| Setting | Default | Description |
|---|---|---|
| Auto Start Tracking | `true` | Starts eye tracking at BeginPlay and requests permission. |
| Fine Mode | `true` | Fine (precise gaze) or coarse eye tracking. |
| Stale Frame Threshold | `10` | Number of identical frames in a row before an eye is marked `Stale`. |

**Blueprint:** `GetLatestSample()`, `IsTracking()`

### XREye Logger

Writes the reader's samples to a CSV at a fixed period.

| Setting | Default | Description |
|---|---|---|
| Sample Period | `0.125 s` (8 Hz) | Time between rows, *T*. Minimum 0.005 s. |
| Auto Start | `true` | Starts logging at BeginPlay. |
| File Name | `XREyeLog` | Start of the file name. The date and time are added: `XREyeLog_20261217_130500.csv`. |
| Output Folder | *(empty)* | Empty: `Saved/XREyeLogs`. A name like `MyTest`: `Saved/MyTest`. A full path is used as given. |

**Blueprint:** `StartLogging()`, `StopLogging()`, `IsLogging()`, `GetCurrentFilePath()`, `GetRowsWritten()`, `GetResyncCount()`, `GetElapsedSeconds()`, `SetReader()`, `AddExtension()`

### XREye Display

A world-space widget component that shows the live data. Attach it to the camera.

- Default position: 35 cm forward, 12 cm left, 13 cm up (about 19° left and 19° up from straight ahead), turned to face the wearer; scale 0.045. The panel sizes itself to its content (Draw at Desired Size).
- Gaze angles are relative to the camera, so looking straight ahead reads about 0°. `R`/`L` and `U`/`D` give the direction.
- **Enable Passthrough** (default `true`): at BeginPlay, when a headset session is running, switches the headset to alpha-blend mode so the room shows wherever the scene draws nothing. It needs the [Passthrough](#passthrough-optional) project settings; with a full scene (sky, floor) nothing changes. Untick it for a fully virtual app.
- To use your own panel, see [Custom display](#custom-display).

---

## Output

### Where the files go

| Platform | Location |
|---|---|
| Editor (PC) | `YourProject/Saved/XREyeLogs/` |
| Headset | The app's `Saved/XREyeLogs/` folder, typically `/sdcard/Android/data/<package name>/files/UnrealGame/<Project>/<Project>/Saved/XREyeLogs/` |

The exact path is printed in the log when logging starts (`XREyeLogger: logging to …`) and is available from `GetCurrentFilePath()`.

To copy files from the headset to your PC:
```
adb pull /sdcard/Android/data/<package name>/files/UnrealGame/<Project>/<Project>/Saved/XREyeLogs/ .
```

### CSV columns

| Column | Description |
|---|---|
| `Time` | Wall-clock time `HH:MM:SS.mmm` |
| `ElapsedSec` | Seconds since the file was opened (actual write time) |
| `ScheduledSec` | Seconds since the file was opened (scheduled time, multiples of *T*) |
| `Frame` | Engine frame number |
| `TrackingMode` | `NotTracking`, `Left`, `Right` or `Both` |
| `LeftBlinkCount`, `RightBlinkCount` | Blinks counted so far for each eye |
| `LeftStatus`, `RightStatus` | `Valid`, `Shut`, `Invalid`, `Stale` or `NoData` |
| `LeftOriginX/Y/Z`, `RightOriginX/Y/Z` | Eye position in world space (Unreal units, cm) |
| `LeftDirX/Y/Z`, `RightDirX/Y/Z` | Gaze direction in world space (unit vector) |
| *(extension columns)* | Added by any `XREyeLogExtension`, see below |

Origin and direction cells are **empty unless that eye's status is `Valid`**.

`ElapsedSec − ScheduledSec` is the timing error of each row. If the app falls more than one period behind (for example, while paused in the background), the logger skips ahead to the next due time instead of writing a burst of rows. These skips are counted as **resyncs**.

### Removing the headset

When the headset is taken off, rows keep coming for a moment as the eyes leave the sensors: first `Shut`, then `Invalid`, with empty gaze cells. The headset then pauses the app briefly, and no rows are written during the pause. When the headset is put back on, logging continues in the same file. The pause shows as a jump in `ElapsedSec` and is counted as a resync.

When system UI takes over eye tracking (for example, opening the app launcher), the app keeps running and rows continue with `TrackingMode = NotTracking` and `Invalid` for both eyes. Normal rows resume when you return to the app.

---

## Adding your own columns

Implement **XREyeLogExtension** on a component of the same actor as the logger. It's found automatically; or call `AddExtension()` for another object.

| Function | Called | Returns |
|---|---|---|
| `GetExtraColumnHeaders` | Once, when a file opens | Your column names |
| `GetExtraColumnValues(Sample)` | Once per row | One value per column, for that sample |

Columns are fixed when a file opens. An extension added while logging takes effect from the next file. Both functions can be implemented in Blueprint or C++.

---

## Custom display

To restyle the panel, make your own Widget Blueprint with **XREye Display Widget** as its parent class, and set it as **Widget Class** on the XREye Display component. The C++ fills any of these widgets that it finds by name. All are optional, so leave out any you don't want:

| Name | Type | Shows |
|---|---|---|
| `StatusText`, `StatusIcon` | Text, Image | Tracking / Not Tracking (green / red) |
| `LeftStateText`, `RightStateText` | Text | Eye status and blink count |
| `LeftOriginText`, `RightOriginText` | Text | Gaze origin |
| `LeftAngleText`, `RightAngleText` | Text | Head-relative yaw and pitch |
| `TimeText` | Text | Current time |
| `RecordingIcon`, `LoggingText`, `LoggingDetailText` | Image, Text, Text | Recording time and rows; *T* and resyncs |

For anything else, override the **On Sample Updated** event, which receives the same sample every frame.

---

## Android XR project settings

A new VR Template project needs a few settings before it runs on an Android XR headset. These are the settings XREyeLogger was tested with. Set them in **Edit → Project Settings**, or add the lines to the files in your project's `Config/` folder with the editor closed (skip any that are already there).

| Setting | Where in Project Settings | Value |
|---|---|---|
| Start in VR | Project → Description → Settings → **Start in VR** | On |
| Minimum / Target SDK | Platforms → Android → APK Packaging → **Minimum SDK Version** / **Target SDK Version** | 34 |
| Package for Meta Quest | Platforms → Android → Advanced APK Packaging → **Package for Meta Quest devices** | Off |
| Extra settings for `<application>` | Platforms → Android → Advanced APK Packaging | Empty (remove any Quest `supportedDevices` line) |
| Forward shading | Engine → Rendering → Forward Renderer → **Forward Shading** | On |
| Mobile HDR | Engine → Rendering → Mobile → **Mobile HDR** | Off |
| Mobile multi-view / instanced stereo | Engine → Rendering → VR → **Mobile Multi-View** / **Instanced Stereo** | On |

The same as config lines:

`Config/DefaultGame.ini`
```ini
[/Script/EngineSettings.GeneralProjectSettings]
bStartInVR=True
```

`Config/DefaultEngine.ini`
```ini
[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]
bBuildForES31=False
ExtraApplicationSettings=
bPackageForMetaQuest=False
MinSDKVersion=34
TargetSDKVersion=34

[/Script/Engine.RendererSettings]
r.ForwardShading=True
r.MobileHDR=False
vr.MobileMultiView=True
vr.InstancedStereo=True
r.Mobile.UseHWsRGBEncoding=False
```

Reopen the project and let the shaders recompile (this can take a while the first time), then package or launch to the headset.

---

## Passthrough (optional)

Passthrough shows the real room wherever your scene draws nothing. It needs four things:

**1. Alpha output.** Add these lines to `Config/DefaultEngine.ini` under `[/Script/Engine.RendererSettings]`, together with the settings above:

```ini
r.Mobile.PropagateAlpha=True
r.PostProcess.PropagateAlpha=True
r.PostProcessing.PropagateAlpha=True
xr.OpenXRInvertAlpha=True
r.Deferred.SupportPrimitiveAlphaHoldout=True
```

The first three carry the scene's alpha channel through the mobile renderer and post-processing; `xr.OpenXRInvertAlpha` inverts it for the OpenXR compositor; `r.Deferred.SupportPrimitiveAlphaHoldout` lets individual objects punch holes to the room. `xr.OpenXRInvertAlpha` has no checkbox in Project Settings, so it must be added to the file. Passthrough also needs **Mobile HDR off** (see the table above).

**2. An empty level, set as the startup map.** Wherever you want to see the room, the level must draw nothing: no sky sphere, sky light, sky atmosphere, volumetric clouds, fog or floor. The VR Template's `VRTemplateMap` has a floor and props, so make a new level:

1. **File → New Level → Empty Level**.
2. Add a **Player Start** (recommended): click **Quickly add to the project** (the cube with a green **+** in the toolbar) → **Basic → Player Start**, and set its **Location** to `0, 0, 0` in Details. Its arrow shows which way you face at start. Without one, the game mode spawns your pawn at the world origin and logs a warning, which also works.
3. Add a **Directional Light** (optional): **+** → **Lights → Directional Light**. The XREye panel doesn't need light, but anything lit you add (hands, controllers, objects) would otherwise be black.
4. Leave **World Settings → GameMode Override** as **None**, so the level uses the project's game mode (in the VR Template, `VRGameMode`, which spawns `VRPawn`).
5. **File → Save Current Level As…**, for example `Content/Maps/PassthroughMap`.
6. **Edit → Project Settings → Maps & Modes**, under **Default Maps**, set both:
   - **Game Default Map** = your new level. This is the level the packaged app opens from the headset's app library; without it the app still loads `VRTemplateMap`.
   - **Editor Startup Map** = your new level, so the editor opens it.

   Settings save automatically.

**Which level runs where:**
- **Play** in the editor runs the level open in the editor (its name is on the editor tab).
- **Launch** (**Platforms → Android → your device → Launch**) also runs the level **open in the editor**, whatever Maps & Modes says. It's the quickest way to test on the headset.
- A **packaged app** (Package Project, opened from the headset's app library) runs the **Game Default Map**.

Packaging includes the Game Default Map automatically. Under **Project Settings → Packaging → List of maps to include in a packaged build**, an empty list packages every map in the project; adding just your level there makes packaging faster (optional). When the app starts, the device log shows `LoadMap: /Game/Maps/PassthroughMap` (or your level's path). In the editor the empty background appears black; on the headset it shows the room.

> Alternatively, open `VRTemplateMap`, delete everything except **Player Start** and **DirectionalLight**, and save it under a new name with **Save Current Level As…**, then set that as the Game Default Map.

**3. Turn passthrough on at runtime.** The settings above only make passthrough *possible*; the app must also ask the headset to blend its image with the camera view. **XREye Display does this for you**: its **Enable Passthrough** setting (on by default) switches to alpha-blend mode at BeginPlay. When it works, the device log shows `LogHMD: Environment Blend Mode set to: 3.`

If you don't use XREye Display, or want to control this yourself, untick **Enable Passthrough** and add **Set Environment Blend Mode** with **New Blend Mode = 3** to your pawn's **Event BeginPlay** instead. In the VR Template, the simplest place is a new pin on the **Sequence** after the *Is Head Mounted Display Enabled* branch.

**4. Reopen, recompile and repackage.** Close the editor after editing the files, reopen the project, let the shaders recompile, and package again.

The `.ini` settings and the level are project-wide, so the plugin doesn't change them for you.

> **Tip (optional):** for a clean view of the room, hide the VR Template's virtual hands, which otherwise float over your real ones. In `VRPawn`, select **HandLeft** and **HandRight** and tick **Hidden in Game** (not *Visible*, which the template switches back on at runtime). Hand input keeps working.

---

## Troubleshooting

| Problem | Fix |
|---|---|
| Panel shows *No XREye Reader* | Add an **XREye Reader** to the same actor as the display. |
| Panel shows *Not Tracking* in the editor | Expected with no headset. Eye tracking only runs on the device. |
| App crashes about a second after launch with *"Failed to wait on acquired swapchain image"* (`XR_ERROR_CALL_ORDER_INVALID`) | Two things are needed, and either one missing causes this crash. (1) The [Android XR project settings](#android-xr-project-settings) aren't applied: the device log shows `App is packaged for Oculus Mobile OpenXR` and `targetSdkVersion: 32`. Apply them, reopen the project and package again. (2) Google's **Hand Interaction** plugins aren't enabled. Check that `HandInteraction` and `HandInteractionInputDevice` are in `Plugins` and ticked in **Edit → Plugins** (XREyeLogger enables them automatically), then restart and package again. In a working app the device log shows `LogHandInteraction: Created interaction bindings` right after start-up. The crash message appears in the Output Log when you use **Launch**, or in `adb logcat`. |
| App runs but no passthrough (black background) | Check, in this order: (1) **Enable Passthrough** is ticked on XREye Display (or your pawn calls **Set Environment Blend Mode (3)**); without it the device log has no `Environment Blend Mode set to: 3` line (see [Passthrough](#passthrough-optional), step 3); (2) `r.Mobile.PropagateAlpha=True` and `xr.OpenXRInvertAlpha=True` are in `DefaultEngine.ini`; the device log line `Found PropagateAlpha = 0` means they are missing; (3) the level has no sky, fog or floor behind you. |
| App crashes on launch for another reason | Check the [Android XR project settings](#android-xr-project-settings), especially *Start in VR*, SDK 34 and *Mobile HDR* off. For the exact cause, run `adb logcat -d > crash.txt` right after the crash. |
| Status stays *NoData* on the headset | Allow the eye-tracking permission (system settings → apps → your app), and make sure eye calibration has been done on the headset. |
| Panel is blank or in the wrong place | The XREye Display must be a child of the **Camera**. Check **Widget Class** is set. |
| Many resyncs in the editor | The editor slows down when its window isn't focused. Untick **Editor Preferences → Performance → Use Less CPU when in Background**. |
| Build fails with "cannot open file" | Close the editor and build from Visual Studio, not Live Coding. If it persists, the path may be too long: move the project closer to the drive root (e.g. `C:\UEProjects\MyProject`). |
| "*Project* could not be compiled. Try rebuilding from source manually." | Check that Visual Studio 2022 with the *Game development with C++* workload is installed. If it is and the error remains, convert the project to C++: move the plugin folders out of `Plugins`, open the project, add a C++ class (**Tools → New C++ Class → None**), close the editor, move the plugins back and reopen. If it still fails, build manually, either the project's `.sln` in Visual Studio (**Development Editor / Win64**) or from the command line (see [Building from the command line](#building-from-the-command-line)); the output shows the real error. |
| Build fails with `C3859: Failed to create virtual memory for PCH` / `C1076: internal heap limit reached` ("paging file is too small") | Windows ran out of memory while compiling many plugins at once. Close other programs and build with fewer plugins: keep the four required Google plugins and `XREyeLogger`, then add Google's other plugins back a few at a time. Alternatively, increase the page file (**System Properties → Advanced → Performance Settings → Advanced → Virtual memory**). |
| Build or packaging fails with "path too long" | Move the project closer to the drive root, so that the full path stays well under Windows' 260-character limit. |


### Building from the command line

You can build the project, including XREyeLogger and Google's plugins, without opening Visual Studio. This is the same as **Build Solution** in Visual Studio, and the output shows the exact error if something fails to compile.

1. **Close the Unreal Editor.**
2. Open **Command Prompt** (or PowerShell, Windows Terminal, or Git Bash/MSYS).
3. Run this command as one line, changing the engine path, the project name and the `.uproject` path to yours:

```bat
"C:\Program Files\Epic Games\UE_5.6\Engine\Build\BatchFiles\Build.bat" MyProjectEditor Win64 Development -Project="C:\UEProjects\MyProject\MyProject.uproject" -WaitMutex
```

- `MyProjectEditor` is your project's name followed by `Editor` (for a project called `EyeTest`, use `EyeTestEditor`).
- `-Project=` is the full path to your `.uproject`. Because the command names the project, you can't accidentally build a different one.
- In **PowerShell**, put `& ` in front of the command (`& "C:\Program Files\...\Build.bat" ...`). In **Git Bash/MSYS**, use forward slashes in the engine path (`"/c/Program Files/Epic Games/UE_5.6/Engine/Build/BatchFiles/Build.bat"`).

A successful build ends with `Result: Succeeded`. Warnings from Google's `AndroidXR.Build.cs` (CS0649, CS0414) are expected and can be ignored. Then open the project as usual.

---

## Citation

If you use XREyeLogger in research, please cite:

> N. Alhouti and S. Altouq, "Real-Time Instrumentation System for Eye Tracking in Android XR," in *Proc. 32nd International Symposium on Artificial Life and Robotics (AROB 2027)*, Beppu, Japan, January 2027.

The plugin version evaluated in the paper is **v0.1.0**.

---

## License

Copyright 2026 Naser Alhouti and Shadan Altouq.

Licensed under the **Apache License, Version 2.0**. See [LICENSE](LICENSE).

### Third-party

- Eye icon: [Google Material Symbols](https://fonts.google.com/icons), Apache License 2.0.
- Requires Google's [Android XR Extensions for Unreal](https://github.com/android-xr/android-xr-unreal-vendor-plugin), which is distributed separately under its own licence and is not included in this repository.
- Android XR documentation for Unreal: [developer.android.com/develop/xr/unreal](https://developer.android.com/develop/xr/unreal)
- Unreal Engine is a trademark of Epic Games, Inc. This project is not affiliated with or endorsed by Epic Games, Google or Samsung.