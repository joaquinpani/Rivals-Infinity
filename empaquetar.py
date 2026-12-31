from pathlib import Path
import zipfile,sys,hashlib,shutil
root=Path(__file__).resolve().parent
out=root.parent/'publicar'
out.mkdir(exist_ok=True)
pack=out/'Infinity-recursos.zip'
shared=['Instalar.cmd','LEEME.md','LICENSE','CREDITOS.md','build/Infinity.exe','build/Atlas.exe','build/Title.exe','build/RoAPad_50.dll','installer/setup.py','installer/recursos.json','arte50.ps1','orden_steam.py','rutas50.py','preparar50.py']
if hashlib.sha256(pack.read_bytes()).hexdigest() not in (root/'Instalar.cmd').read_text():raise ValueError('Versión de recursos no válida')
for variant in ['Ligero','Completo']:
 f=out/f'Infinity-{variant}.zip'
 with zipfile.ZipFile(f,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for s in shared:z.write(root/s,s)
  if variant=='Completo':z.write(pack,pack.name,compress_type=zipfile.ZIP_STORED)
 with zipfile.ZipFile(f) as z:
  assert not z.testzip()
 print(f.name,f.stat().st_size)
