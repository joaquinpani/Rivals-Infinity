# Orbit security notice

**Please pause installation while the detections are investigated.** Keep antivirus protection enabled. If your security software blocks Orbit, leave the file quarantined. Do not add an exclusion.

I want this project to be safe to use. A Workshop user reported a Microsoft Defender alert named `Trojan:Win32/Bearfoos.A!ml`. We do not have the affected file’s hash. I cannot confirm the cause or classify the report as a false positive.

## Checks on January 1, 2027

Both Windows installers are unsigned. Local Microsoft Defender custom file scans with security intelligence 1.469.74.0 reported no threats for either file. VirusTotal returned the following results. Engine versions, timing and verdicts can vary. These checks cannot guarantee safety.

| Build | SHA-256 | VirusTotal detections |
|---|---|---|
| 1.2.0, matching the GitHub release digest | `ecdb5c3f6623bf8bc392cc1a245e7221513a5f727c85e7a67db87c81bf520cec` | [7 of 69](https://www.virustotal.com/gui/file/ecdb5c3f6623bf8bc392cc1a245e7221513a5f727c85e7a67db87c81bf520cec) |
| 2.0.0, local candidate | `415ab809dbcdea1119d199f72d7ed79b5acc4073f831000992558d0cbc4012f1` | [10 of 69](https://www.virustotal.com/gui/file/415ab809dbcdea1119d199f72d7ed79b5acc4073f831000992558d0cbc4012f1) |

Microsoft’s engine on VirusTotal identified the 2.0 candidate as `Trojan:Win32/Wacatac.B!ml`. This differs from the community report. The 2.0 executable is being held for review.

Orbit extracts a bundled ZIP into a temporary folder, runs Python and PowerShell, and builds a separate local game copy with modified assets and a controller DLL. The candidate can also create a desktop shortcut. These operations are visible in [the installer](installer/Orbit.cs), [the setup script](installer/setup.py) and [the interface code](installer/Nebula.cs). We have not established which behavior or file triggered the alerts.

If you see a warning, please [send me a report](https://github.com/joaquinpani/Rivals-Infinity/issues/new) with the version, detection name, antivirus product, date and SHA-256 if available. Remove personal paths, account names and private information from screenshots. Do not upload your game or restore a quarantined file to collect details. [Microsoft’s sample review portal](https://www.microsoft.com/en-us/wdsi/filesubmission) accepts reports for investigation.

## VirusTotal screenshots

### Orbit 1.2.0
![Orbit 1.2.0 scan](media/virustotal-1.2.jpg)

### Orbit 2.0.0 candidate
![Orbit 2.0.0 scan](media/virustotal-2.0.jpg)
