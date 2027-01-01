import sys
from pathlib import Path
sys.path.append(str(Path(__file__).resolve().parent))
from installer.setup import *
from prepare50 import snapshot,active_file

PACK_SHA256 = 'e87b5418881b6e367d9e4250f6cbafd093ba9b075ab71ec753e856f0826b0e90'

def verified_manifest(pack):
    # Check the same bytes that the ZIP reader will use, even during preflight.
    import io
    with pack.open('rb') as stream:
        data = stream.read(64 * 1024 * 1024 + 1)
    require(len(data) <= 64 * 1024 * 1024 and sha(data) == PACK_SHA256,
            'Damaged Orbit resources. Check the original installer.')
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        return json.loads(z.read('manifest.json'))

def main():
    command=sys.argv[1]
    if command=='find':
        print(game_dir())
        return
    source=Path(os.environ['ORBIT_GAME']).resolve()
    pack=BASE.parent/PACK_NAME
    m=verified_manifest(pack)
    for name in ['RivalsofAether.exe','data.win']:
        require((source/name).is_file() and digest(source/name)==m['base'][name],
                'Select the original Steam folder for Rivals of Aether 2.1.9.1.')
    require(powershell(),'Install PowerShell 7 to continue.')
    n=len(snapshot(active_file())[0])
    require(n>0,'Download at least one Workshop fighter.')
    print(f'{n} fighters found')
    if command=='check':
        stage=lite_stage()
        if stage:
            print('Workshop='+str(stage))
    if command=='install':
        old=os.environ.get('ORBIT_PREVIOUS')
        install(Path(os.environ['ORBIT_TARGET']),pack,PACK_SHA256,
                source,Path(old) if old else None,True)

if __name__=='__main__':
    try:
        main()
    except Exception as e:
        sys.exit(str(e))
