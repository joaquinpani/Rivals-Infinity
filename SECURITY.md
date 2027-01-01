# Orbit security and antivirus reports

[Return to the security notice](README.md#security-notice) · [Tests](TESTS.md) · [Report a concern](https://github.com/joaquinpani/Rivals-Infinity/issues/new)

## If Windows or VirusTotal warns you

Keep antivirus enabled. Leave a blocked file in quarantine; do not restore it to calculate its hash. If you still have an unblocked download, you can identify the file without executing it:

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\Orbit.exe
```

A matching SHA-256 identifies the bytes, not their safety. Orbit is not Authenticode-signed. If reporting an alert, include the detection label, product, date, filename, and hash if already available; redact personal directories and account information. Do not upload your installed game or private logs.

## Orbit 2.0.2 — current security report

SHA-256: `d995b852f6e31384d7893a02c18cd908d2bb59b819a5c08e6ddc1253550c9daf`

**6 of 69 security vendors flagged Orbit 2.0.2 as malicious.** Scan completed January 1, 2027. Microsoft reported `Undetected` for this exact build. [View the complete live VirusTotal report](https://www.virustotal.com/gui/file/d995b852f6e31384d7893a02c18cd908d2bb59b819a5c08e6ddc1253550c9daf).

![VirusTotal report for Orbit 2.0.2: six detections](https://github.com/user-attachments/assets/8ac78379-5590-4de7-bc86-55522399b409)

The six current vendor verdicts are:

- **Arctic Wolf — `Unsafe`.** General risk classification.
- **Bkav Pro — `W32.Malware.C115A208`.** Vendor-specific malware identifier.
- **MaxSecure — `Trojan.Malware.300983.susgen`.** Trojan classification; the detection rule is not disclosed.
- **SecureAge — `Malicious`.** General classification.
- **Tamiza — `ML:MSIL/Generic.T5`.** Generic machine-learning classification of managed code.
- **Trapmine — `Malicious.high.ml.score`.** Vendor-specific model score.

These labels are warnings, not six independently verified infections. They do not attribute the verdict to a source instruction. Earlier scans were for different builds and are preserved in the repository history; this page displays the current build only. A player previously reported Defender's `Trojan:Win32/Bearfoos.A!ml` without an executable hash, so we cannot associate that report with this particular release. No vendor has confirmed that its current verdict is a false positive. [Why local and VirusTotal results can differ](https://docs.virustotal.com/docs/antivirus-verdict-differs).

## What the code actually does

This section documents the published 2.0.2 source. It explains legitimate operations that may be examined by an antivirus reviewer; it does **not** assign any verdict to a specific instruction without the vendor's evidence. The six current detections do not disclose their actual triggering rules.

### 1. Steam discovery and Workshop subscriptions
[paths50.py](paths50.py#L17-L34) locates Steam and its game libraries. [steam_order.py](steam_order.py#L17-L51) uses the active Steam account identifier to find local subscription metadata. This is necessary so players can use any downloaded Workshop fighters instead of a hardcoded list. The catalog stores fighter IDs, names and ordering. Source image paths are used during local processing; do not post these paths in bug reports.

### 2. Package verification and temporary extraction
[Orbit.cs](installer/Orbit.cs#L227-L257) validates the expected archive entries and rejects duplicate, empty, unexpected or oversized entries before extracting to a temporary directory. [orbit.py](orbit.py#L9-L29) checks the resource archive's SHA-256 before using its manifest. [setup.py](installer/setup.py#L126-L180) uses bundled verified assets if available and checks the integrity of any fallback resource download from the project release. This is needed to prepare a standalone mod without distributing the original game.

### 3. Python and PowerShell
[RuntimeTrust.cs](installer/RuntimeTrust.cs#L31-L70) checks interpreter signatures and expected publishers before using Python and PowerShell for the GUI installation flow. The interpreters generate local portraits and catalog data. This check does not sign Orbit itself, and the manual installer follows a different flow.

### 4. Independent copy of the game and controller integration
[setup.py](installer/setup.py#L222-L286) validates the original game and prepares a separate staging directory, checks the required files and modifies the game library reference in that copy. [Control50.cpp](src/Control50.cpp) coordinates the in-game controller integration and overlay. It is necessary because the new selector interacts with the game. The 2.0.2 change corrects an invalid C file-open mode from `to` to `a`, which is standard append mode for the local diagnostic log, not a change designed to bypass antivirus detection.

[Infinity.cs](Infinity.cs#L14-L50) compares five installed components with the local integrity record. That record helps detect accidental changes but can itself be changed; it is not a digital signature.

### 5. Display-state recognition and portraits
[monitor50.h](src/monitor50.h#L17-L69) reads a limited screen region to recognize the game's visual state and synchronize the character selection, intro and transitions. The code checks that the game is foreground and not minimized; overlapping windows can appear in the region. The reviewed code did not show transmission of those pixels. [prepare50.py](prepare50.py#L30-L92) verifies PNG structure, size and dimensions; a damaged optional profile is omitted from the temporary copy. [artwork50.ps1](artwork50.ps1#L134-L147) prepares local icons for the roster.

### 6. Music, desktop shortcuts and uninstall
[Audio.cs](installer/Audio.cs#L10-L35) opens bundled installer tracks in temporary files and attempts to delete them at exit. [Nebula.cs](installer/Nebula.cs#L377-L401) creates the optional desktop shortcut with the game's launcher as its target. [FolderPicker.cs](installer/FolderPicker.cs) invokes the native Windows folder selection dialog. [Orbit.cs](installer/Orbit.cs#L130-L206) checks the managed directory and requires explicit confirmation before backup or Recycle Bin operations; linked directories are checked. These are expected installer operations, documented so users and antivirus reviewers can inspect them.

## Evidence and limits

The earlier local review compared all 150 inspected installer method instruction sequences to the locally rebuilt version, four tracks and 27 embedded resources, and the control library. The 2.0.1 test suite passed 20 tests; the 2.0.2 working build also passed the temporary installation test with 107 fighters and preserved the 175 original Steam file hashes. See [TESTS.md](TESTS.md). The [historical behavior report](https://www.virustotal.com/gui/file/044993fb18a779bd88ffd4e291d050fc956d32b55cbb64f4ebd3407de538f734/behavior) showed startup and temporary audio files but did not verify a complete installation or game session.

The current scan is for the exact 2.0.2 binary; its result is not a guarantee of safety. Open source, local tests and hash comparisons all help with review but cannot guarantee the absence of malicious or vulnerable behavior.

## Vendor review and responsible reporting

Only each security vendor can confirm that its alert was incorrect or revise its classification. [VirusTotal explains how to request a false-positive review](https://docs.virustotal.com/docs/false-positive). For Defender, use the [Microsoft security submission portal](https://www.microsoft.com/en-us/wdsi/filesubmission). Any response should be associated with the exact hash reviewed. Until a vendor confirms a correction, its verdict remains unresolved. We welcome reports and do not ask players to override antivirus protections.
