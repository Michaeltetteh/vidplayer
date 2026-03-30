# vidplayer
A hardware-accelerated media player built with FFmpeg, OpenGL, Dear ImGui, and miniaudio.

---

## Dependencies

| Library | Notes |
|---|---|
| [FFmpeg](https://ffmpeg.org/) | libavcodec, libavformat, libavutil, libswscale, libswresample, libavfilter, libavdevice |
| [GLFW](https://www.glfw.org/) | Auto-fetched via CMake FetchContent |
| [GLM](https://github.com/g-truc/glm) | Auto-fetched via CMake FetchContent |
| [Dear ImGui](https://github.com/ocornut/imgui) | Bundled in `lib/imgui/` |
| [ImGuiFileDialog](https://github.com/aiekick/ImGuiFileDialog) | Bundled in `lib/ImGuiFileDialog/` |
| [glad](https://glad.dav1d.de/) | Bundled in `lib/glad/` |
| [miniaudio](https://miniaud.io/) | Bundled in `lib/miniaudio/` |

**Prerequisites:** CMake ≥ 3.22, a C++17 compiler, OpenGL drivers.

---

## Building

### Windows (MSVC)

1. Install [Visual Studio 2022/2026](https://visualstudio.microsoft.com/) with the **Desktop development with C++** workload.
2. Install [CMake](https://cmake.org/download/) ≥ 3.22.
3. Download prebuilt FFmpeg Windows binaries (shared, x64) from [BtbN/FFmpeg-Builds](https://github.com/BtbN/FFmpeg-Builds/releases) and extract to `C:\ffmpeg` (the folder should contain `include\`, `lib\`, and `bin\`).
4. Configure and build:

```powershell
cmake -B build -G "Visual Studio 17 2022" -DFFMPEG_ROOT="C:\ffmpeg"
# or for VS 2026:
cmake -B build -G "Visual Studio 18 2026" -DFFMPEG_ROOT="C:\ffmpeg"

cmake --build build --config Release --parallel
cmake --build build --config Debug --parallel
```

5. Copy FFmpeg DLLs next to the executable so it can run:

```powershell
Copy-Item "C:\ffmpeg\bin\*.dll" "build\Release\" -Force
```

**Output:** `build\Release\vidplayer.exe`

---

### Linux

1. Install dependencies via your package manager:

```bash
# Debian / Ubuntu
sudo apt install cmake build-essential libffmpeg-dev \
    libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev \
    libxcursor-dev libxi-dev libwayland-dev libxkbcommon-dev \
    libasound2-dev pkg-config

# Arch
sudo pacman -S cmake base-devel ffmpeg mesa libx11 libxrandr \
    libxinerama libxcursor libxi wayland libxkbcommon alsa-lib pkgconf

# Fedora
sudo dnf install cmake gcc-c++ ffmpeg-devel mesa-libGL-devel \
    libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel \
    libXi-devel wayland-devel libxkbcommon-devel alsa-lib-devel pkgconf
```

2. Configure and build:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

**Output:** `build/vidplayer`

---

### macOS

1. Install [Homebrew](https://brew.sh/), then install dependencies:

```bash
brew install cmake ffmpeg pkg-config
```

2. Configure and build:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

**Output:** `build/vidplayer`

---

## Running

```bash
# Linux / macOS
./build/vidplayer

# Windows (PowerShell)
.\build\Release\vidplayer.exe
```

---

## Build Options

| CMake Variable | Default | Description |
|---|---|---|
| `FFMPEG_ROOT` | _(empty)_ | Path to FFmpeg installation prefix (Windows / custom prefix) |
| `CMAKE_BUILD_TYPE` | `Debug` | `Debug` \| `Release` \| `RelWithDebInfo` \| `MinSizeRel` |