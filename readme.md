# PPUC Colorizing DMD

PPUC Colorizing DMD is the editor for Serum colorizations of pinball DMD frames: it turns frame
dumps into colorized frames, with backgrounds, sprites, dynamic zones, color rotations and
scenes, and exports the `.cROMc` that [libserum](https://github.com/PPUC/libserum) 3.0 and later
plays on a machine, in VPX or in PPUC.

It runs on Windows, macOS (Apple silicon) and Linux. It opens the projects of the Win32
ColorizingDMD editor (CDMD 3.17.3) and converts them; a project saved here is one project file
(`.cdmd`), which the Win32 editor cannot open.

![The editor with a frame of Attack From Mars: the colorized frame above the original one, the
frame list below, comparison masks and backgrounds on the left, the frame's settings on the
right](docs/screenshots/editor.png)

## What it does

- **Projects from frame dumps**: a new project from a frame dump of a ROM, more frames added from
  further dumps. Original frames of 128x32, 128x16, 192x64 and 256x64.
- **Coloring**: drawing tools, selections, copy and paste across frames, auto copy, recolor
  helpers, 64-color palettes, color rotations, and HD frames of 256x64 beside the SD ones.
- **Telling frames apart**: comparison masks, dynamic masks for scores and other changing
  content, same frames and common pixels.
- **Sprites and backgrounds**: sprites found in the frames and drawn over them, with their
  detection areas, and backgrounds behind the frame's content.
- **Scenes**: frame sequences played by trigger, with scaling between SD and HD.
- **Checking the result**: the Runtime view shows what libserum renders for a frame, the frame
  tester identifies frames as a machine does, DMD output sends the picture to a real display
  (ZeDMD, PIN2DMD, PinDMD3, Pixelcade and more), and the PuP tester plays the project's PuP pack.
- **Publishing**: the `.cROMc` export, PUP triggers, DOF events, speaker lights for PPUC/DMD and
  a license for the colorization, among them the
  [PPUC Colorization License](handbook/en/44-ppuc-colorization-license.md).
- **Teams**: a project shared by several authors on GitHub, with their changes merged.
- **Plugins**: the editor hosts VPX plugins, and plugins of its own extend it through its
  [editor API](plugin-api).

![The Sprites list and the frame's sprites and palette sections](docs/screenshots/sprites.png)

The interface is in English, German and French.

## Downloads

Releases are under [Releases](https://github.com/PPUC/PPUC-Colorizing-DMD/releases); 4.0.0 is
the first. The packages of every build are on the
[Actions](https://github.com/PPUC/PPUC-Colorizing-DMD/actions) page (`Help -> About` shows your
version).

## Plugins

Plugins for the editor, each with its own project page and releases:

- [TransitionFX](https://github.com/PPUC/PPUC-CDMD-TransitionFX-plugin): transitions to black,
  to white or to another frame, on new frames or as a scene.
- [ComfyUI Workflows](https://github.com/PPUC/PPUC-Colorizing-DMD-ComfyUI-Plugin): colorized
  SD pictures through a ComfyUI workflow, proposed for the HD plane.
- [SeedVR Upscaler](https://github.com/PPUC/PPUC-Colorizing-DMD-SeedVR-Plugin): colorized SD
  pictures upscaled to the HD plane with SeedVR2, which runs as a service on a computer with an
  NVIDIA GPU.
- [AI Assist](https://github.com/PPUC/PPUC-Colorizing-DMD-AI-Assist-Plugin): an AI assistant
  (Claude Code, Claude Desktop) works on the open project through a local MCP endpoint; its
  changes are ordinary undoable edits. For a closed group of testers.

The editor installs plugins of the
[plugin store](https://github.com/PPUC/colorizing-plugins) with `Plugins -> Plugin Store...`.
Others go into its folder for the plugins you install; their pages say how.

## Handbook and tutorial

The handbook is built into the editor (`Help -> Handbook`, `F1`), in English and French. Its
chapters are in [handbook/en](handbook/en/README.md) ([French](handbook/fr/README.md)).

A guided tutorial for new authors, from a frame dump to a published colorization, is built in
too (`Help -> Tutorial`); its chapters are in [tutorial/en](tutorial/en/README.md)
([French](tutorial/fr/README.md)).

![The handbook window](docs/screenshots/handbook.png)

More about the editor and the rest of PPUC is on [ppuc.org](https://ppuc.org/docs/).

## Building

CMake 3.20, a C++20 compiler, Qt 6 (Widgets) and a checkout of
[libserum](https://github.com/PPUC/libserum) beside this repository (`../libserum`, or set
`COLORIZINGDMD_LIBSERUM_DIR`):

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

The release packages are made by `packaging/package-<windows|linux|macos>.sh`; see
`.github/workflows/qt-editor.yml` for the whole setup, including the DMD output and video
plugins.

## The Win32 editor

The Win32 editor this one replaces ([ColorizingDMD](https://github.com/zesinger/ColorizingDMD) by zesinger, CDMD, last version 3.17.3) is kept at
the tag [`v3.17.3`](https://github.com/PPUC/PPUC-Colorizing-DMD/tree/v3.17.3):

```sh
git checkout v3.17.3            # its sources, to build with Visual Studio
git show v3.17.3:ColorizingDMD.cpp
```

Its tutorials still explain the concepts: a
[comprehensive tutorial](https://www.pincabpassion.net/t15414-comprehensive-tuto-about-colorizingdmd)
and the [videos by Dtatane](https://www.youtube.com/watch?v=PJWOm6L_Lhc&list=PL_BgMMKhwOKJ9EieULq_tjClotEdiR6MO).

## License

PPUC Colorizing DMD is free software: you can redistribute it and/or modify it under the terms
of the GNU General Public License as published by the Free Software Foundation, either version
3 of the License, or (at your option) any later version. See [LICENSE](LICENSE).

The editor uses libserum, which goes back to Zed's
[zesinger/libserum](https://github.com/zesinger/libserum) (GPLv2 or later).
