# PROJECT GOTHAM RACING 4 — PC recompilation

A static recompilation of *Project Gotham Racing 4* (Xbox 360, Title Update 2) for Windows, built
on the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) and the D3D12 renderer of
[pgr4-native](https://github.com/shaunsingh/pgr4-native) (MIT, vendored in `pgr4-native/`, see
`pgr4-native/VERSION`), with its own launcher (`PGR4Launcher.exe`).

## Features

- **Any frame rate**, with the game's own timing kept: physics, sounds and effects behave as on
  the console.
- **Any resolution and aspect ratio** (16:9, 16:10, 21:9, 32:9, the race's display at the edges of
  the screen), windowed, borderless or fullscreen; resolution scale, MSAA, anisotropic filtering,
  sharpness, brightness, motion blur.
- **NVIDIA DLSS, AMD FSR and Intel XeSS**, with frame generation (DLSS multi frame generation
  also on RTX 40 cards).
- **DLSS 5** (Neural Rendering) on RTX 40 and 50 cards, with DLSS and your own `nvngx_dlssnr.dll`
  beside the game: that file is NVIDIA's and is not included.
- **Ambient occlusion** (XeGTAO), **volumetric fog and lights**, **ENHANCED EFFECTS** and
  **ENHANCED DETAILS** (more detail and draw distance, up to ULTRA+), **ENHANCED CROWD** (every
  spectator near the camera in 3D), optional **HD textures**.
- **Custom race**: 11 more race modes from the game's own events (a line of the CHEATS menu turns
  them on) and 13 more weathers.
- **Vibration rebuilt from the game's own physics and sounds**: DualSense adaptive triggers and
  haptics, Xbox impulse triggers; the original rumble is still there.
- **Racing wheels**, over DirectInput, set on a test track: steering, pedals, H-pattern shifter,
  clutch, handbrake, and force feedback made from the game's own physics, or the game's original
  one. The guide, with the wheels recognised: [docs/steering_wheels.md](docs/steering_wheels.md).
- **Online play**: the game's own online mode, with parties, custom and ranked races, friends, the
  players online, leaderboards and ghosts. An account is made in the launcher (a nickname and a
  password).
- **Split screen**, horizontal or vertical, and **System Link** over a LAN or a VPN.
- **Your own radio stations**, made in the launcher from your own music files.
- **Keyboard** as player 1 or 2, with your own keys, shown as the button icons.
- **Achievements screen** and notices, photos also saved as PNG, photos and replays deletable.
- **Launcher**: finds the game (its folder or its Xbox 360 ISO), its title update and DLC, sets the
  graphics options, benchmarks the PC to propose them, prepares the shaders, installs new versions from
  GitHub; 13 languages.

**No game files are included.** You need your own copy of the game: its `default.xex`, and the
Title Update 2 `default.xexp`. The code in `generated/` is produced on your PC from your
`default.xex`, so it is not in this repository.

## Requirements

- Windows 10 or 11, x64, a Direct3D 12 GPU
- Visual Studio 2022 (MSVC x64 libraries and headers, Windows SDK)
- LLVM (clang / clang++), CMake 3.25 or later, Ninja
- Git

## Folder layout

The build expects these folders side by side:

```
<root>\
  pgr4\                        this repository
  rexglue-sdk\                 ReXGlue SDK, commit bd833a2 + patches\rexglue-sdk.diff
  thirdparty\fidelityfx-sdk\   AMD FidelityFX SDK (FSR SDK 2.3.0)
  thirdparty\streamline\       NVIDIA Streamline SDK 2.14.16 (+ patch)
  thirdparty\XeGTAO\           Intel XeGTAO (XeGTAO.h, XeGTAO.hlsli, LICENSE)
  thirdparty\xess\              Intel XeSS SDK 3.0.2
  thirdparty\RenoDX\            RenoDX's LICENSE
  thirdparty\eos\SDK\           Epic Online Services C SDK 1.20.1.3 (optional: the online mode)
  online_ids\                   your own services' identifiers (optional: the online mode)
```

## Build

Run every command from a *x64 Native Tools Command Prompt for VS 2022* with LLVM and Ninja on the
`PATH`.

1. **ReXGlue SDK**, patched and installed:

   ```
   git clone https://github.com/rexglue/rexglue-sdk.git
   cd rexglue-sdk
   git checkout bd833a2
   git submodule update --init --recursive
   git apply ..\pgr4\patches\rexglue-sdk.diff
   cd thirdparty\libmspack
   git apply ..\..\..\pgr4\patches\rexglue-sdk-libmspack.diff
   cd ..\..
   cmake --preset win-amd64
   cmake --build --preset win-amd64-release
   cmake --install out\build\win-amd64 --config Release
   cd ..
   ```

   The SDK is installed in `rexglue-sdk\out\install\win-amd64`.

2. **FidelityFX** (signed DLLs and headers): clone
   [GPUOpen-LibrariesAndSDKs/FidelityFX-SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK)
   (FSR SDK 2.3.0) into `thirdparty\fidelityfx-sdk`.

3. **Streamline** (DLSS, frame generation, Reflex): download the Streamline SDK 2.14.16 from
   [NVIDIA-RTX/Streamline](https://github.com/NVIDIA-RTX/Streamline/releases), unpack it into
   `thirdparty\streamline`, then make in `include\sl_pcl.h` the one-line change that
   `patches\streamline-sl_pcl-cxx23-to_underlying.diff` describes (`#if __cplusplus == 202302L`
   becomes `#if 0 && __cplusplus == 202302L`): the header does not compile in C++23 without it.
   DLSS 5 also uses its `external\ngx-sdk\include` and `external\nvapi` headers.

4. **XeGTAO** (ambient occlusion, built into `pgr4.exe`): from
   [GameTechDev/XeGTAO](https://github.com/GameTechDev/XeGTAO) (branch `master`), copy
   `Source\Rendering\Shaders\XeGTAO.h`, `Source\Rendering\Shaders\XeGTAO.hlsli` and `LICENSE` into
   `thirdparty\XeGTAO`.

5. **XeSS** (upscaler, frame generation, XeLL; signed DLLs and headers): download
   `XeSS_SDK_3.0.2.zip` from [intel/xess](https://github.com/intel/xess/releases/tag/v3.0.2) and
   unpack it into `thirdparty\xess` (`inc\`, `bin\`, `LICENSE.txt`).

6. **RenoDX's license** (DLSS 5's composition and look settings come from it): copy `LICENSE` from
   [clshortfuse/renodx](https://github.com/clshortfuse/renodx) into `thirdparty\RenoDX`.

7. **The game's executables**: copy the disc's `default.xex` and Title Update 2's
   `default.xexp` into `pgr4\assets\`.

8. **Online mode** (optional: without it everything else builds and plays the same). It needs your
   own Epic Online Services product and your own Firebase project; the ones of the releases are not
   in this repository.
   - Unpack Epic's C SDK 1.20.1.3 into `thirdparty\eos` (`SDK\`, `ThirdPartyNotices\`).
   - `online_ids\epic.toml`: `product_id`, `sandbox_id`, `deployment_id`, `client_id`,
     `client_secret`. `online_ids\firebase.toml`: `api_key`, `project_id`.
   - In Firebase: e-mail and password sign-in, Firestore, and the rules of `config\firestore.rules`.

9. **Code generation and build**:

   ```
   cd pgr4
   ..\rexglue-sdk\out\install\win-amd64\bin\rexglue.exe codegen pgr4_manifest.toml
   cmake --preset win-amd64-release -Drexglue_DIR=../rexglue-sdk/out/install/win-amd64/lib/cmake/rexglue
   cmake --build out\build\win-amd64-release
   ```

   `pgr4.exe`, `PGR4Launcher.exe` and their files are in `out\build\win-amd64-release`.

## Playing

Start **`PGR4Launcher.exe`**, not `pgr4.exe`: started on its own, `pgr4.exe` opens the launcher
and closes. The launcher finds (or lets you choose) the game's folder, the title update and the
DLC, writes its `pgr4.toml` from `pgr4.default.toml`, prepares the shaders, then starts the game.
Saves and caches go to `Documents\pgr4` (`cache_root` in `pgr4.toml` moves the caches).

Play with a controller, a racing wheel ([its guide](docs/steering_wheels.md)), or the keyboard (the
launcher's KEYBOARD page).

## Repository contents

| Folder | Contents |
|---|---|
| `src/` | the game's hooks, menus, profile and launcher |
| `pgr4-native/` | the D3D12 renderer (MIT, with local changes) |
| `config/` | codegen settings for Title Update 2, the online mode's Firestore rules |
| `shaders/` | replacement pixel shaders (HLSL) |
| `textures/` | replacement textures |
| `patches/` | the changes to the ReXGlue SDK, libmspack and Streamline |
| `docs/` | the guide of the racing wheels |
| `tools/` | development scripts (some have paths of the original setup in them) |
| `generated/rexglue.cmake` | the SDK's CMake boilerplate; the rest of `generated/` comes from codegen |

The optional HD texture pack (`textures_hd.pak`) is not part of this repository.

## Credits

- [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk): the recompiler and runtime.
- [pgr4-native](https://github.com/shaunsingh/pgr4-native) (MIT): the D3D12 renderer this one
  started from.
- [RTX40MFG-Unlock](https://github.com/dashdogy/RTX40MFG-Unlock) by dashdogy (MIT): DLSS Multi
  Frame Generation on RTX 40 series GPUs (`pgr4-native/src/native/mfg_unlock*`).
- [XeGTAO](https://github.com/GameTechDev/XeGTAO) by Intel (MIT): the ambient occlusion (with DLSS,
  FSR and MSAA).
- [XeSS](https://github.com/intel/xess) by Intel (Intel Simplified Software License): the XeSS
  upscaler, its frame generation and XeLL; its DLLs and license ship beside the game.
- [Epic Online Services](https://onlineservices.epicgames.com) by Epic Games: the online races and
  parties; its DLL and notices ship beside the game.
- [FFmpeg](https://ffmpeg.org) (LGPL 2.1): the game's sound and the player's own radios.
- [RenoDX](https://github.com/clshortfuse/renodx) by Carlos Lopez Jr. (MIT), and its DLSS 5 add-on
  [RenoDX-DLSS5-Generic](https://github.com/Yukikaze20170315/RenoDX-DLSS5-Generic) (MIT): the
  luminance rule and the look settings of DLSS 5 (`pgr4-native/src/native/neural_rendering.cpp`).
- [PGR4-ReGPU](https://github.com/zer0ducksgiven/PGR4-ReGPU) (MIT): the cars' projected shadow fix
  and the method of recording the driver's calls on their own thread.

The licenses of the libraries built into the game are in the release's `licenses\` folder.
