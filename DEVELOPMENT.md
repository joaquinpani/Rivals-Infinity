# Build Rivals Infinity on Windows

Install Visual Studio 2022 desktop C++ tooling for x86, the Windows SDK and .NET Framework 4.x, Python 3.10+ and PowerShell 7. Open PowerShell in the source checkout.

## Build

Download the [Beta 04 resource archive](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-recursos.zip), SHA-256 `e87b5418881b6e367d9e4250f6cbafd093ba9b075ab71ec753e856f0826b0e90`, into the project root.

```powershell
.\build.cmd test
python -I -S -B build-orbit.py .\Infinity-recursos.zip
Get-FileHash -Algorithm SHA256 .\build\Orbit.exe
```

The first step builds the control DLL, launcher, graphics utilities and icon tests. The second verifies resources, packages the explicit files listed in [build-orbit.py](build-orbit.py), and compiles Orbit. Do not package your Steam installation. Compiler build IDs and timestamps can change the hash between builds.

## Code map

- [Control50.cpp](src/Control50.cpp) and [Control50.def](src/Control50.def): controller integration and exported interface. Preserve header ordering.
- [gallery50.h](src/gallery50.h), [roster.h](src/roster.h), [icon_match.h](src/icon_match.h): character selection and icon recognition.
- [ready.h](src/ready.h), [pulse.h](src/pulse.h), [digit.h](src/digit.h), [finish.h](src/finish.h): presentations and countdown; [sound50.h](src/sound50.h), [mix.h](src/mix.h): sound.
- [Orbit.cs](installer/Orbit.cs): installation management. [Audio.cs](installer/Audio.cs): installer soundtrack. [Nebula.cs](installer/Nebula.cs), [Surface.cs](installer/Surface.cs): animation, controls and shortcut. [FolderPicker.cs](installer/FolderPicker.cs): native folder chooser.
- [setup.py](installer/setup.py): local staging. [Atlas.cs](installer/Atlas.cs): texture processing. [Title.cs](installer/Title.cs): optional title silhouettes.
- [Infinity.cs](Infinity.cs): launcher and catalog refresh. [prepare50.py](prepare50.py), [artwork50.ps1](artwork50.ps1): generate local files.

Regenerate the portal animation using NumPy and Pillow with `python installer/render_portal.py`. To create previous-style manual packages, place Infinity-recursos.zip in a folder named publicar alongside the project and run `python package.py`.

## Tests and security

Follow [TESTS.md](TESTS.md) and [SECURITY.md](SECURITY.md) before distributing a new build. Do not claim historical scan results apply to a new hash.
