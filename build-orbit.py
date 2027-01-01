from pathlib import Path
import zipfile,subprocess,os,hashlib,sys
base=Path(__file__).resolve().parent
os.chdir(base)
out=base/'build'
out.mkdir(exist_ok=True)
pack=Path(sys.argv[1]).resolve()
if hashlib.sha256(pack.read_bytes()).hexdigest()!='e87b5418881b6e367d9e4250f6cbafd093ba9b075ab71ec753e856f0826b0e90':
    raise ValueError('Unexpected resource digest')
files=['LICENSE','CREDITS.md','installer/setup.py','installer/recursos.json','installer/reuse.json','orbit.py','prepare50.py','artwork50.ps1','paths50.py','steam_order.py','build/Infinity.exe','build/RoAPad_50.dll','build/Atlas.exe','build/Title.exe']
with zipfile.ZipFile(out/'Orbit.zip','w',zipfile.ZIP_DEFLATED) as z:
    for f in files:z.write(f,f)
    z.write(pack,'Infinity-recursos.zip',compress_type=zipfile.ZIP_STORED)
if '--pack' not in sys.argv:
    wpf=Path(os.environ['WINDIR'])/'Microsoft.NET/Framework64/v4.0.30319/WPF'
    audio=[f'/resource:media/audio/{key}.mp3,{key}' for key in ('void','galaxy','flight','ready')]
    references=['/reference:'+str(wpf/name) for name in ('PresentationCore.dll','UIAutomationClient.dll','UIAutomationTypes.dll','WindowsBase.dll')]

    subprocess.run([Path(os.environ['WINDIR'])/'Microsoft.NET/Framework64/v4.0.30319/csc.exe','/nologo',*references,*audio,'/codepage:65001','/target:winexe','/optimize+','/win32icon:media\\Orbit.ico','/resource:media\\portal-orbit.gif,portal','/resource:media\\rivals-infinity.png,logo','/resource:build\\Orbit.zip,pack','/reference:System.IO.Compression.dll','/reference:System.IO.Compression.FileSystem.dll','/reference:Microsoft.VisualBasic.dll','/out:build\\Orbit.exe','installer\\Orbit.cs','installer\\Nebula.cs','installer\\Surface.cs','installer\\Audio.cs','installer\\RuntimeTrust.cs','installer\\FolderPicker.cs'],check=True)
