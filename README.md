# Rivals Infinity

> [!IMPORTANT]
> **[Has VirusTotal or Windows flagged Orbit as malware? Read the security notice before installing.](#security-notice)**
> Antivirus detections remain unresolved. If your antivirus blocks or quarantines Orbit, leave it quarantined. Never disable protection or add an exclusion to install Infinity.

![Rivals Infinity Workshop cover](media/Rivals%20Infinity%20-%20Workshop%20Cover.png)

Rivals Infinity is an independent local-play fan mod for *Rivals of Aether* on Windows. It reorganizes Steam Workshop fighters into pages of 50, brings a new interface to local Versus, and adds cosmic battle introductions, music and sound effects. You need your own Steam copy of the game; the installer creates a separate local installation rather than overwriting Steam.

[Orbit installer](#orbit) · [Installation guide](INSTALL.md) · [Gallery](#gallery) · [Security](SECURITY.md) · [Development](DEVELOPMENT.md) · [Credits](CREDITS.md)

[![Watch the launch trailer](https://img.youtube.com/vi/2nyj5qQEW_U/maxresdefault.jpg)](https://www.youtube.com/watch?v=2nyj5qQEW_U)

## Orbit

Orbit is the open-source installer and launcher for Infinity. Its animated portal guides you from choosing an installation mode through selecting paths and creating a desktop shortcut.

![Orbit walkthrough](media/orbit-walkthrough.gif)

### Choose your installation

<img src="media/orbit-home.png" alt="Orbit home screen" width="480">

- **Full installation:** choose this for a fresh installation or when you need the English resources.
- **Lite installation:** reuse compatible, verified resources from an earlier Infinity installation or [Infinity Lite](https://steamcommunity.com/sharedfiles/filedetails/?id=3867554080). The stage alone does not install the character selector, introductions or music.
- **Already installed?** selects an existing Infinity launcher to restore its shortcut.
- **Uninstall:** removes an Orbit-managed copy only after confirmation; you can retain the entire directory as a backup.

### Choose your folders

<img src="media/orbit-full.png" alt="Full installation routes and shortcut choice" width="480">

Auto-detect searches your Steam library. Browse opens Windows' modern native folder chooser, allowing you to navigate to your original game and a separate installation destination.

<img src="media/orbit-lite.png" alt="Lite setup" width="480">

After installation, Orbit can launch Infinity or restore a missing desktop shortcut. Uninstall is shown on this second screen only when a managed installation exists.

<img src="media/orbit-installed.png" alt="Existing installation controls" width="480">

**[Orbit 2.0.2 preview release](https://github.com/joaquinpani/Rivals-Infinity/releases/tag/orbit-v2.0.2)** · [Build from source](DEVELOPMENT.md) · [Verified tests and limits](TESTS.md)

Requirements: Windows, Steam's *Rivals of Aether* 2.1.9.1, at least 1.6 GB free plus temporary space, Python 3.10+, PowerShell 7 and at least one downloaded Workshop fighter. See [the full installation guide](INSTALL.md).

### What changed in 2.0.2

- Fixed a crash in the control library caused by an invalid file-opening mode when recording the game log. It now appends to the log correctly.
- The launcher reports failed game exits and explains when another Infinity launcher is active.
- Browse uses the Windows Common Item Dialog.
- The Uninstall button participates in the page animations, has a distinct visual style and is hidden on the new-installation route.
- The installer retains its portal, soundtrack and local installation workflow.

## Security notice

Two players reported antivirus warnings or installation troubles. We take those reports seriously and are documenting the actual results rather than hiding them.

**Orbit 2.0.1: 7 detections out of 70 engines.** [VirusTotal report](https://www.virustotal.com/gui/file/a2ab91de3ab0bbe26202f42049203fa5f054c164ba052af8b53e6154bb186543)

![VirusTotal report for Orbit 2.0.1](media/virustotal-2.0.1.jpg)

**Orbit 2.0.0 with four tracks: 8 detections out of 67 engines.** [VirusTotal report](https://www.virustotal.com/gui/file/044993fb18a779bd88ffd4e291d050fc956d32b55cbb64f4ebd3407de538f734)

![VirusTotal report for Orbit 2.0.0](media/virustotal-2.0.0-four-tracks.jpg)

These are vendor verdicts on individual builds, not eight or seven independently identified infections. They do not identify a source-code line. The new 2.0.2 build must be assessed separately; we do not claim it is free of detections or that earlier classifications are confirmed false positives.

Read **[the detailed security report](SECURITY.md)** for each vendor's exact label, source locations, why these operations exist, verification results and how to report a warning. Orbit is unsigned. If you are not comfortable installing it, wait; do not override your security software.

## Gallery

### Main menu

<img src="media/Rivnfinity%20-%20Menu.png" alt="Infinity main menu" width="650">

### Workshop character selector

<img src="media/Captura%20de%20pantalla%202026-12-29%20203943.png" alt="Page-based character selector" width="650">

Play with up to four local participants, choose your own characters and configure CPU opponents, colors and costumes. Your installed Workshop content is catalogued locally when the launcher runs.

### Battle introductions and READY

<img src="media/Rivals%20Infinity%20-%20Battle%20Intros.png" alt="Fighter presentation" width="650">

<img src="media/Rivals%20Infinity%20-%20Intro%20Logo.png" alt="Infinity symbol in battle introduction" width="650">

The characters shown are examples of compatibility with independently downloaded Workshop mods. Their creators retain their rights. See [Workshop information](STEAM.md) and [credits](CREDITS.md).

## Credits

Joaquín Pani (Joaquín Maker), JM Studios, directed the project and selected and tested the changes. AI tools were used during development. *Rivals of Aether* was created by Aether Studios. Rivals Infinity is an independent fan project, not affiliated with Aether Studios.

[Full credits](CREDITS.md) · [GPLv3 license](LICENSE) · [Release history](https://github.com/joaquinpani/Rivals-Infinity/releases) · [Report a bug](https://github.com/joaquinpani/Rivals-Infinity/issues/new)
