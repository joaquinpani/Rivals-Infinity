from pathlib import Path
import zipfile,sys,hashlib,shutil
root=Path(__file__).resolve().parent
out=root.parent/'publicar'
out.mkdir(exist_ok=True)
pack=out/'Infinity-recursos.zip'
shared=['Install.cmd','INSTALL.md','LICENSE','CREDITS.md','build/Infinity.exe','build/Atlas.exe','build/Title.exe','build/RoAPad_50.dll','installer/setup.py','installer/recursos.json','artwork50.ps1','steam_order.py','paths50.py','prepare50.py']
if hashlib.sha256(pack.read_bytes()).hexdigest() not in (root/'Install.cmd').read_text():raise ValueError('Invalid resource version')
for variant in ['Light','Full']:
 f=out/f'Infinity-{variant}.zip'
 with zipfile.ZipFile(f,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for s in shared:z.write(root/s,s)
  if variant=='Full':z.write(pack,pack.name,compress_type=zipfile.ZIP_STORED)
 with zipfile.ZipFile(f) as z:
  assert not z.testzip()
 print(f.name,f.stat().st_size)
