from installer.setup import *
from prepare50 import snapshot,active_file

def main():
    command=sys.argv[1]
    if command=='find':
        print(game_dir())
        return
    source=Path(os.environ['ORBIT_GAME']).resolve()
    pack=BASE.parent/PACK_NAME
    with zipfile.ZipFile(pack) as z:
        m=json.loads(z.read('manifest.json'))
    for name in ['RivalsofAether.exe','data.win']:
        require((source/name).is_file() and digest(source/name)==m['base'][name],
                'Select the original Steam folder for Rivals of Aether 2.1.9.1.')
    require(shutil.which('pwsh'),'Install PowerShell 7 to continue.')
    n=len(snapshot(active_file())[0])
    require(n>0,'Download at least one Workshop fighter.')
    print(f'{n} fighters found')
    if command=='check':
        stage=lite_stage()
        if stage:
            print('Workshop='+str(stage))
    if command=='install':
        old=os.environ.get('ORBIT_PREVIOUS')
        install(Path(os.environ['ORBIT_TARGET']),pack,'e87b5418881b6e367d9e4250f6cbafd093ba9b075ab71ec753e856f0826b0e90',
                source,Path(old) if old else None,True)

if __name__=='__main__':
    try:
        main()
    except Exception as e:
        sys.exit(str(e))
