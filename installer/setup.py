"""Infinity installer. Build a separate, version-checked copy without touching Steam."""
import hashlib, json, os, re, shutil, struct, subprocess, sys, tempfile, urllib.request, zipfile
from pathlib import Path
BASE = Path(__file__).resolve().parent
sys.path.insert(0, str(BASE.parent))
from rutas50 import steam_root, libraries, workshop

def require(ok, reason):
    if not ok:
        raise ValueError(reason)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def digest(path):
    with path.open('rb') as f:
        h = hashlib.sha256()
        for block in iter(lambda:f.read(1048576), b''):
            h.update(block)
        return h.hexdigest()

def game_dir():
    for library in libraries(steam_root()):
        apps = library / 'steamapps'
        manifest = apps / 'appmanifest_383980.acf'
        if not manifest.is_file():
            continue
        entry = re.search(r'"installdir"\s*"([^"]+)"',manifest.read_text(errors='replace'))
        if entry and Path(entry[1]).name == entry[1]:
            path = apps / 'common' / entry[1]
            if (path / 'RivalsofAether.exe').is_file():
                return path
    raise ValueError('No se encontró Rivals of Aether en Steam.')

def u(b,p):
    return struct.unpack_from('<I', b, p)[0]

def put(b,p,n):
    struct.pack_into('<I', b, p, n)

def seq(b,p):
    return [u(b,p+4+i*4) for i in range(u(b,p))]

def chunks(b):
    p=8
    parts={}
    while p<len(b):
        parts[bytes(b[p:p+4])]=p+8
        p+=8+u(b,p+4)
    require(p==len(b) and u(b,4)==len(b)-8,'Formato de juego desconocido')
    return parts

def image(b,t):
    start=u(b,t+8)
    end=b.index(b'IEND\xaeB\x60\x82',start)+8
    return start,end,b[start:end]

def group_item(b,i):
    start=u(b,20+4*i)
    return b[start+4:start+4+u(b,start)]

def group(b,replacements):
    count=u(b,16)
    result=bytearray(b[:u(b,20)])
    for i in range(count):
        data=replacements.get(i,group_item(b,i))
        put(result,20+i*4,len(result))
        result.extend(struct.pack('<I',len(data))+data)
        if i+1<count:
            result.extend(bytes(-len(result)%4))
    put(result,4,len(result)-8)
    put(result,12,len(result)-16)
    for i in range(count):
        require(group_item(result,i)==replacements.get(i,group_item(b,i)),'Error de audio')
    return result

def graphics(game,z,m,work):
    b=bytearray((game/'data.win').read_bytes())
    parts=chunks(b)
    textures=seq(b,parts[b'TXTR'])
    audio=seq(b,parts[b'AUDO'])
    for pos,delta in m['header']:
        b[pos]^=delta
    for i in m['pages']:
        (work/f'{i}.base.png').write_bytes(image(b,textures[i])[2])
        (work/f'{i}.delta').write_bytes(z.read(f'{i}.delta'))
    shutil.copyfile(game/'splash.png',work/'splash.base.png')
    (work/'splash.delta').write_bytes(z.read('splash.delta'))
    subprocess.run([BASE.parent/'build/Atlas.exe','apply',work],check=True)
    shutil.copyfile(work/'splash.png',game/'splash.png')
    for i in sorted(m['pages'],reverse=True):
        start,end,_=image(b,textures[i])
        page=(work/f'{i}.png').read_bytes()
        page+=bytes((end-start-len(page))%128)
        added=len(page)-(end-start)
        for t in textures[i+1:]:
            put(b,t+8,u(b,t+8)+added)
        for p in (parts[b'TXTR']-4,4):
            put(b,p,u(b,p)+added)
        b[start:end]=page
    new=chunks(b)[b'AUDO']
    for i,addr in enumerate(audio):
        put(b,new+4+i*4,addr+new-parts[b'AUDO'])
    require(all(b[u(b,t+8):u(b,t+8)+8]==b'\x89PNG\r\n\x1a\n' for t in textures),'Atlas inválido')
    (game/'data.win').write_bytes(b)

BASE_HASH = 'f09f3ec5d9f75a3c96727e26ebea17e440f3623cb47c9a50a090e0b0fa742fce'
MUSIC = {
    "infinity_47.ogg": "19e69a6babe09cc8a960d8ac50ac9759d83fdd44d4539ef9cf68e8ade17a939a",
    "infinity_48.ogg": "f43f27f23d7c8a8fe9713dd763d99e925463e6328f9d142995a78d92e86d0fd5",
    "infinity_51.ogg": "818a941964ab232365f06e603ab5b854931927f20ac334b0efeb54cc3a82ba4c",
    "infinity_52.ogg": "e428af1eee6868d3d4e5d43024eeec3bf9d4ef5e2d7b45cee88bec9c758c6ac9",
    "infinity_53.ogg": "1ad64b3bfa89eb18818f4cee514498c8e7e45b3813977fec22afaa80cae5ac65",
    "infinity_54.ogg": "6784fc7f971471d336d25d09deaa1f95697829869eb6ca8a16cc219902c50afa"
}

def local_music(root):
    # Only accept the six known audio payloads. Never run code from Workshop.
    for first in root.glob('*/sounds/infinity_47.ogg'):
        try:
            tracks = {}
            for name, checksum in MUSIC.items():
                f = first.parent / name
                if f.stat().st_size > 3000000:
                    break
                data = f.read_bytes()
                if sha(data) != checksum:
                    break
                tracks[int(name[-6:-4])] = data
            if len(tracks) == 6:
                return tracks
        except OSError:
            continue
    return {}

def get_pack(path, expected):
    tracks = {}
    if not path.exists():
        tracks = local_music(workshop(steam_root()))
        if not tracks and os.environ.get('LOCALAPPDATA'):
            tracks = local_music(Path(os.environ['LOCALAPPDATA'])/'RivalsofAether'/'workshop')
        if tracks:
            path = path.with_name('Infinity-base.zip')
            expected = BASE_HASH
            print('Infinity Orbit detectado. Se reutilizan las seis pistas verificadas.')
    if not path.exists():
        url = 'https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.2/' + path.name
        with tempfile.TemporaryDirectory(dir=path.parent) as d:
            tmp = Path(d) / 'download'
            with urllib.request.urlopen(url,timeout=90) as src, tmp.open('xb') as dst:
                shutil.copyfileobj(src,dst)
            require(digest(tmp)==expected,'Falló la verificación de la descarga.')
            tmp.rename(path)
    require(digest(path)==expected,'Recursos incompletos o incompatibles.')
    return path, tracks

def install(target,pack,expected):
    source=game_dir()
    require(not target.exists(),'Ya existe el destino. Escoge una carpeta nueva.')
    require(shutil.which('pwsh') and sys.version_info>=(3,10),'Se necesitan PowerShell 7 y Python 3.10 o posterior.')
    for lib in libraries(steam_root()):
        require(not target.resolve().is_relative_to((lib/'steamapps').resolve()),'Elige una carpeta fuera de Steam.')
    pack, tracks = get_pack(pack,expected)
    with zipfile.ZipFile(pack) as z:
        m=json.loads(z.read('manifest.json'))
        for name,h in m['base'].items():
            require((source/name).is_file() and digest(source/name)==h,'Versión de Steam no compatible. Archivo '+name)
        target.parent.mkdir(parents=True,exist_ok=True)
        require(shutil.disk_usage(target.parent).free>1600000000,'Se necesitan 1,6 GB libres.')
        with tempfile.TemporaryDirectory(dir=target.parent,prefix='infinity-') as tmp:
            stage=Path(tmp)/'Infinity'
            game=stage/'Versus50'
            game.mkdir(parents=True)
            (stage/'build').mkdir()
            for name in m['base']:
                shutil.copyfile(source/name,game/name)
                require(digest(game/name)==m['base'][name],'Steam cambió la instalación durante la copia.')
            for f in ('orden_steam.py','rutas50.py','preparar50.py','arte50.ps1','LICENSE','build/Infinity.exe'):
                shutil.copyfile(BASE.parent/f,stage/f)
            shutil.copyfile(BASE.parent/'build/RoAPad_50.dll',game/'RoAPad_50.dll')
            exe=game/'RivalsofAether.exe'
            data=exe.read_bytes()
            for provider in ('xinput1_3.dll','xinput1_4.dll'):
                for enc in ('ascii','utf-16-le'):
                    data=data.replace((provider+'\0').encode(enc),'RoAPad_50.dll\0'.encode(enc))
            require(sha(data)==m['exe'],'Versión de controles incompatible.')
            exe.write_bytes(data)
            for f in ('InfinityLogo.bgra','Nebula.bank','Infinity.ico'):
                (game/f).write_bytes(z.read(f))
            for lang,changes in m['locale'].items():
                f=game/('LOC_'+lang+'.txt')
                lines=f.read_bytes().splitlines(keepends=True)
                for idx,replacement in changes:
                    lines[idx]=replacement.encode()
                f.write_bytes(b''.join(lines))
            graphics(game,z,m,Path(tmp))
            for g,entries in m['groups'].items():
                f=game/f'audiogroup{g}.dat'
                changes = tracks if g=='2' and tracks else {i:z.read(f'sound/{g}-{i}') for i in entries}
                f.write_bytes(group(f.read_bytes(),changes))
            # The six example mods remain in their authors' Workshop folders.
            root = workshop(steam_root())
            if any((root / item / 'sprites').is_dir() for item in
                   ('1869814191','2108835464','2058032269','2003067816','2249417003','2934718204')):
                try:
                    subprocess.run([BASE.parent/'build/Title.exe',root,Path(tmp)/'title.bin'],check=True,timeout=60)
                    (Path(tmp)/'title.bin').rename(game/'aliento.bin')
                except (OSError,subprocess.SubprocessError):
                    print('Portada opcional no disponible. Se conserva la base.')
            subprocess.run([stage/'build/Infinity.exe','--check'],check=True)
            (stage/'LEEME.txt').write_text('Joaquin Maker · Infinity beta. Abre build/Infinity.exe con Steam activo y Rivals en modo ventana. Requiere luchadores de Workshop. Para desinstalar cierra el juego y elimina solo esta carpeta.',encoding='utf-8-sig')
            stage.rename(target)
    print(target/'build/Infinity.exe')

if __name__=='__main__':
    try:
        install(Path(sys.argv[1]).resolve(),Path(sys.argv[2]).resolve(),sys.argv[3])
    except Exception as e:
        print(str(e),file=sys.stderr)
        sys.exit(1)
