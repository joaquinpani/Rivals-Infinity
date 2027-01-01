# Building on Windows

Install Visual Studio 2022 with x86 desktop C++, Windows SDK and .NET Framework 4.x. Run `build.cmd test` from the repository root. The build directory contains the x86 DLL, launcher, silhouette generator and atlas processor.

- Control50.cpp and Control50.def export the controller interface. Keep the header order intact.
- gallery50.h, roster.h and icon_match.h handle navigation and matching. tests/icons.cpp compares 1,024 deterministic synthetic scores.
- ready.h, pulse.h, digit.h and finish.h handle confirmation, intros, reset and countdown. sound50.h and mix.h manage audio.
- Infinity.cs refreshes the roster with steam_order.py, paths50.py, prepare50.py and artwork50.ps1 before launch. Keep generated folders private.
- installer/setup.py verifies hashes and stages the private copy before renaming it. Atlas.cs applies texture changes to local files. Title.cs builds optional silhouettes.

## Orbit

On Windows x64, download [Infinity-recursos.zip](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-recursos.zip) and run `python build-orbit.py Infinity-recursos.zip` after building. The script checks SHA-256 and embeds an explicit file list into build/Orbit.exe.

installer/Orbit.cs hosts the interface. orbit.py checks the game and roster. installer/recursos.json lists the package contents and installer/reuse.json identifies reusable assets. Light mode never imports previous executables or scripts.

For manual packages, put Infinity-recursos.zip in a folder named publicar beside the repository and run `python package.py`. Never share installed game files.

## Portal interface

The menu uses media/portal-orbit.gif. Regenerate it with Python, NumPy and Pillow by running `python installer/render_portal.py` from the repository root. The animation uses 64 frames at 40 ms each. The flight scene runs until setup finishes. The optional shortcut effect asks Windows for the newly created desktop icon position and uses an estimated free primary desktop cell until Explorer reports the final position.

Default and English both support Full and Lite. English is the only bundled language. Auto-detect reads Steam library manifests and looks for the Infinity Workshop item.

## Existing installations and audio

For Orbit-managed installations, Restore shortcut recreates the desktop link without reinstalling. For an older manual copy, Already installed? lets you choose the existing Infinity launcher. Keep the launcher in place. The shortcut points to it.

Sound on/off controls only Orbit. Original ambient music and interface sounds were generated with Sound and edited for timing and looping. The files in media/audio are embedded at build time. The preview simulates installation and does not modify shortcuts.
