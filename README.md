# ZoomPlus Reborn

A modern recreation of GipsySoft's classic **ZoomPlus 1.8** screen magnifier for Windows, rebuilt from scratch in C++17/Win32.

## Features

- Live screen magnification (2x–64x), follow-mouse or fixed point of interest
- Crisp pixel scaling or real bilinear smoothing
- Colour readout (RGB / Hex / HSL) with copy + global hotkeys
- Pixel grid overlay, freeze frame, on-screen source highlight
- Drag-select to copy/save regions (PNG, BMP, JPEG)
- Per-Monitor-V2 DPI aware; dark/light theme follows Windows live
- Single self-contained ~600 KB exe — no installer, no dependencies

## Download

Grab `ZoomPlus.exe` from the [latest release](../../releases/latest). Windows 10 (1803+) or Windows 11.

## Building

Cross-compiles from Linux / WSL2 with MinGW-w64:

```sh
sudo apt install g++-mingw-w64-x86-64 cmake ninja-build
./build.sh
```

Output: `build/ZoomPlus.exe`.

## Credits

Original ZoomPlus © 1999–2005 Russ Freeman / GipsySoft. This project is an independent modern reimplementation and is not affiliated with GipsySoft.
