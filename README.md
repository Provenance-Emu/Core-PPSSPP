# Core-PPSSPP

Static [PPSSPP](https://www.ppsspp.org) engine for Apple platforms, built for
[Provenance](https://provenance-emu.com), the multi-system emulator for iPhone,
iPad and Apple TV
([App Store](https://apps.apple.com/us/app/provenance-app/id1596862805),
[source](https://github.com/Provenance-Emu/Provenance)). It plays Sony
PlayStation Portable (PSP) games: the Allegrex CPU with its interpreter, IR
interpreter and ARM64 / x86-64 JITs, the HLE kernel and system modules, the
OpenGL ES, Vulkan and software GPU backends, save states, and PPSSPP's own UI
and achievement code.

This repository builds the same code as the `PPSSPPEngine` archive Provenance
links today: every native target in `Cores/PPSSPP/Package.swift` and the
third-party libraries they include, such as glslang, SPIRV-Cross, libzip, zstd,
libpng, freetype, Lua, armips and miniupnpc. Provenance's Swift and
Objective-C++ bridge (`PPSSPPGameCore`, `PVPPSSPPCore`), FFmpeg, rcheevos and
MoltenVK stay in the Provenance repository and app.

## Use

Add `https://github.com/Provenance-Emu/Core-PPSSPP.git` at an exact version and
depend on the `libppsspp` product. PPSSPP is C++, so include its headers from
C++ or Objective-C++. They keep the engine's tree under `ppsspp/`:
`#include <ppsspp/Core/System.h>`, `<ppsspp/Core/Config.h>`,
`<ppsspp/Common/System/NativeApp.h>`, `<ppsspp/Common/GPU/thin3d.h>`,
`<ppsspp/Common/GPU/Vulkan/VulkanContext.h>`, `<ppsspp/GPU/GPUState.h>` and so
on. The installed headers are what the bridge includes today, plus everything
they include; their engine-root includes (`#include "Common/Log.h"`) are
rewritten to relative paths so that they work from `ppsspp/`. The
`libppsspp` module covers only `ppsspp_config.h` and
`Common/CommonTypes.h`. Add `.linkedLibrary("c++")` and
`.linkedLibrary("z")` to the consuming target.

The app links the libraries that stay outside the XCFramework, as Provenance
does today:

- **FFmpeg**, PPSSPP's legacy libavcodec 57 ABI, from Provenance's
  `SwiftPM/FFmpeg/PPSSPPFFmpeg.xcframework`. It holds one static
  `libPPSSPPFFmpeg.a` per slice, combining avcodec, avformat, avutil,
  swresample, swscale and avdevice. It is built from the `ffmpeg` submodule of
  the PPSSPP fork by Provenance's `Scripts/cores/build_ppsspp_ffmpeg.sh`. Keep its
  headers (`ppsspp/ffmpeg/ios/universal/include` in this repository's engine
  checkout, `cmake/ffmpeg/ios/universal/include` in Provenance) ahead of any
  newer FFmpeg headers in the app. The engine is built with `USE_FFMPEG=1`.
- **rcheevos**, Provenance's `CRcheevos` (rcheevos 12.3). The engine is built
  with `PPSSPP_EXTERNAL_RCHEEVOS` and `RC_CLIENT_SUPPORTS_HASH`, against the
  `rc_client` headers in `ppsspp/ext/rcheevos/include`, and calls `rc_client_*`
  directly.
- **OpenGL ES** (`OpenGLES.framework`) on iOS, tvOS and Mac Catalyst.
- **MoltenVK**, which the Vulkan loader opens at run time.

Link the archive into its own dynamic framework (Provenance's PVPPSSPP-Dynamic)
and keep Provenance's `-unexported_symbol` linker flags for `glslang`, `SPIRV`,
`spv` and `ppsspp_md5` symbols there. Those flags only hide the symbols from
that framework's exports; they do not rename them. Linking this archive
statically into the same image as another core's copy of glslang would mix the
two or fail with duplicate symbols.

The host defines what PPSSPP's own platform front ends would. Provenance's
bridge already does; `smoke/main.cpp` stubs every one of them:

- `System_GetProperty`, `System_GetPropertyStringVec`, `System_GetPropertyInt`,
  `System_GetPropertyFloat`, `System_GetPropertyBool`, `System_Toast`,
  `System_AskForPermission`, `System_GetPermissionStatus`, `System_Vibrate`,
  `System_Notify`, `System_MakeRequest`, `System_LaunchUrl` and
  `System_CreateAudioBackend`;
- on the iOS code path (iOS, tvOS and Mac Catalyst):
  `System_GetCameraDeviceList`, `copyDeepLinkForPath` and `bindDefaultFBO`;
- on Apple platforms: the `MemArena` methods (Provenance's
  `MemArenaDarwin.cpp`), `TextDrawerCocoa` (upstream's
  `Common/Render/Text/draw_text_cocoa.mm`), and the `DarwinFileSystemServices`
  methods the engine calls (`appropriateMemoryStickDirectoryToUse`,
  `defaultMemoryStickPath`, `setUserPreferredMemoryStickDirectory`,
  `reauthorizeBookmarkByPath`, `stopAccessingPath`, `terminate`);
- on macOS: `__mac_getDeviceList`, `__mac_startCapture` and
  `__mac_stopCapture`.

Provenance's `AppleBatteryClient.m` is host code that the engine never calls,
so it is not part of this archive. The bridge compiles it with the rest of its
sources.

| Platform | Minimum OS | Architectures |
| --- | --- | --- |
| iOS | 17 | arm64 device, arm64 and x86_64 simulator |
| tvOS | 17 | arm64 device, arm64 and x86_64 simulator |
| macOS | 14 | arm64 and x86_64 |
| Mac Catalyst | 17 | arm64 and x86_64 |

macOS has no OpenGL ES. There the GL backend compiles against the Khronos
headers in `provenance/compat/gles` and links inert stubs from
`provenance/compat/gles/gl_stubs.c`; use the Vulkan backend there. On visionOS the SDK ships unavailable GL
declarations. The vision include directory selects Khronos headers for that
backend so it links against the existing weak stubs. Use Vulkan on visionOS.
watchOS remains excluded.

## Layout

- `ppsspp/`: submodule, Provenance's fork of PPSSPP
  ([ppsspp](https://github.com/Provenance-Emu/ppsspp), branch
  `Provenance/develop`), pinned in `engine.json` at the commit Provenance pins.
  It brings its third-party libraries in as nested submodules.
- `provenance/`: engine inputs Provenance maintains outside the fork, copied
  from `Cores/PPSSPP`: the glslang sources PPSSPP builds in place of upstream's
  (`overrides/glslang`), the CMake-generated configuration headers (`config/`),
  `git-version.cpp` and the x86 thunk wrapper. `compat/gles` holds the OpenGL ES
  fallback described above. The preprocessor in `overrides/glslang` differs
  from Provenance's copy in one way: its integer arithmetic, shifts, hex string
  escapes and float exponents no longer overflow, and a skipped `||`/`&&`
  operand no longer reports division by zero.
- `engine.json`: source allowlist, compiler flags per library (the definitions
  and include order of each target in Provenance's `Package.swift`), exported
  headers.
- `smoke/main.cpp`: test program; see below.

### Smoke test

Booting PSP code needs a memory arena, a GPU backend with a graphics context,
flash0 assets and the HLE kernel, which a headless test program cannot supply.
The test therefore drives the CPU core alone: it initializes the MIPS
interpreter, runs a generated integer program frame by frame and checks every
register against a C++ model, saves the CPU state, records the following
frames, loads the state, replays them and checks the replay, then shuts the
core down. Referencing the CPU core links nearly the whole archive, so the test
also checks the complete list of symbols the host must supply.

## Build and release

The build and release tooling is shared by every `Core-*` repository and lives
in [Provenance-Emu/.github](https://github.com/Provenance-Emu/.github/tree/main/scripts/core),
at the commit pinned in `.github/workflows/package.yml`.

1. Update the submodule and `engine.json` together. When Provenance moves its
   pin, compare the native targets in `Cores/PPSSPP/Package.swift` and refresh
   the copies under `provenance/`.
2. Merge to `master`. **Package XCFramework** builds every slice, links the
   test program for every architecture, runs it on macOS and again as a SwiftPM
   consumer, then releases that exact ZIP as the next patch version.

A merge that changes only CI, docs or `smoke/` releases nothing. For a minor or
major version, run **Package XCFramework** by hand on `master` with the tag
(`vMAJOR.MINOR.PATCH`); later merges count up from it. The first release,
v0.1.0, needs this once.

The release commit points `Package.swift` at the new archive and carries the
tag. It sits on no branch, so `Package.swift` on `master` keeps naming an older
release; depend on a version tag, not on the branch.

## License

PPSSPP is licensed under the GNU General Public License version 2 or later
(`ppsspp/LICENSE.TXT`). The bundled libraries keep their own licenses: BSD,
MIT, Apache 2.0, zlib-style and the FreeType License. The license files listed in
`engine.json` ship inside the XCFramework as `LICENSE.txt`. Of the Khronos headers
in `provenance/compat/gles`, the GLES2/GLES3 API headers (`gl2.h`, `gl2ext.h`,
`gl3.h`) are MIT, and the EGL and platform headers (`egl.h`, `eglext.h`,
`eglplatform.h`, `gl2platform.h`, `gl3platform.h`) are Apache-2.0, per their
SPDX tags; `KHR/khrplatform.h` carries the Khronos MIT-style notice.
