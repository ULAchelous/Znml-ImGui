# Znml-ImGui

A software-rendered ImGui library for [Znml](https://github.com/ULAchelous/Znml).

![Znml-ImGui overlay running in a game](docs/screenshot.jpg)

> [!IMPORTANT]
> This library has not been fully tested and may crash at runtime.

> [!NOTE]
> This repository does not include injection code or an Android app.

## Function table

The function-pointer table is defined as `z_imgui_api_t` in
[`include/sdk/imgui.h`](https://github.com/ULAchelous/Znml-ImGui/blob/main/include/sdk/imgui.h)
and exposed through file descriptor 1023.

The library loads early in the game's lifecycle. If file descriptor 1023 is already in use,
change the descriptor to avoid a conflict.

## Build

Configure and build for Android arm64 with:

```bash
cmake --preset android-arm64
cmake --build --preset android-arm64
```

The shared library is generated at `build/libs/arm64-v8a/libzimgui.so`.

## Example code

The [`examples/`](https://github.com/ULAchelous/Znml-ImGui/tree/main/examples) directory
contains Kotlin examples that implement `NativeBridge` and `SurfaceView`.
