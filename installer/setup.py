"""Infinity installer. Build a separate, version-checked copy without touching Steam."""
import hashlib, json, os, re, shutil, struct, subprocess, sys, tempfile, urllib.request, zipfile
from pathlib import Path
BASE = Path(__file__).resolve().parent
sys.path.append(str(BASE.parent))
from paths50 import steam_root, libraries, workshop, powershell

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
    raise ValueError('Steam installation of Rivals of Aether not found.')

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
    require(p==len(b) and u(b,4)==len(b)-8,'Unknown game format')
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
        require(group_item(result,i)==replacements.get(i,group_item(b,i)),'Audio verification failed')
    return result

def graphics(game,z,m,work,patches=None):
    textures_zip=patches or z
    b=bytearray((game/'data.win').read_bytes())
    parts=chunks(b)
    textures=seq(b,parts[b'TXTR'])
    audio=seq(b,parts[b'AUDO'])
    for pos,delta in m['header']:
        b[pos]^=delta
    for i in m['pages']:
        (work/f'{i}.base.png').write_bytes(image(b,textures[i])[2])
        (work/f'{i}.delta').write_bytes(textures_zip.read(f'{i}.delta'))
    shutil.copyfile(game/'splash.png',work/'splash.base.png')
    (work/'splash.delta').write_bytes(textures_zip.read('splash.delta'))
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
    require(all(b[u(b,t+8):u(b,t+8)+8]==b'\x89PNG\r\n\x1a\n' for t in textures),'Invalid atlas')
    (game/'data.win').write_bytes(b)

PACK_NAME = 'Infinity-recursos.zip'
DOWNLOAD = 'https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.2/' + PACK_NAME
INDEX = json.loads((BASE/'recursos.json').read_text(encoding='utf-8'))

def resource_dirs():
    yield BASE.parent
    roots = [p/'steamapps/workshop/content/383980' for p in libraries(steam_root())]
    if os.environ.get('LOCALAPPDATA'):
        roots.append(Path(os.environ['LOCALAPPDATA'])/'RivalsofAether/workshop')
    for root in roots:
        try:
            for item in root.iterdir():
                if item.is_dir():
                    yield item
                    yield item/'Infinity-recursos'
        except OSError:
            continue

def validate(z):
    require(len(z.infolist()) == len(INDEX) and set(z.namelist()) == set(INDEX),
            'Package does not match the Infinity manifest.')
    for name,(size,h) in INDEX.items():
        require(z.getinfo(name).file_size == size and sha(z.read(name)) == h,
                'Incompatible resource: ' + name)

def get_pack(path, expected, temp):
    # A bundled pack is authoritative. Never repair it by silently going online.
    if path.exists():
        require(digest(path)==expected,'Damaged package. Extract the ZIP again.')
        print('Bundled resources verified.')
        return path
    found={}
    for folder in resource_dirs():
        try:
            candidate=folder/PACK_NAME
            if candidate.is_file():
                if digest(candidate)==expected:
                    print('Local package verified. Download skipped.')
                    return candidate
                print('Skipped incompatible local package.')
            for name,(size,h) in INDEX.items():
                if name in found:
                    continue
                f=folder/name
                if f.is_file() and f.stat().st_size==size and digest(f)==h:
                    found[name]=f
        except OSError:
            continue
        if len(found)==len(INDEX):
            break
    missing=sorted(set(INDEX)-set(found))
    downloaded=temp/PACK_NAME
    if missing:
        print('Missing verified resources: '+', '.join(missing))
        print('Downloading fallback package from GitHub.')
        try:
            with urllib.request.urlopen(DOWNLOAD, timeout=90) as src, downloaded.open('xb') as dst:
                require(src.geturl().startswith('https://'),'Insecure download redirect.')
                limit=64*1024*1024
                while block:=src.read(1024*1024):
                    limit-=len(block)
                    require(limit>=0,'Download exceeds the resource limit.')
                    dst.write(block)
        except OSError as e:
            raise ValueError('Download failed. Put Infinity-recursos.zip beside Install.cmd and retry.') from e
        require(digest(downloaded)==expected,'Download verification failed.')
        if not found:
            return downloaded
    print(f'Verified local resources: {len(found)}/{len(INDEX)}')
    combined=temp/'combinado.zip'
    with zipfile.ZipFile(combined,'x') as z:
        for name,f in found.items():
            z.write(f,name)
        if missing:
            with zipfile.ZipFile(downloaded) as source:
                for name in missing:
                    z.writestr(name,source.read(name))
    return combined

LITE_LOGO='2fbdca5e3ee105c6c90dd7741f8727cd13febe42dd916f4b7ee7f683f3807a2d'
LITE_ZIP='29daaa428bace1cfd2d9d27e7740b3463d8d4d1d65eba7d00312cdc3d7a02248'

def stage_assets(folder):
    if not folder:
        return None,None
    # Only these two exact files are accepted. No Workshop code is run.
    def verified(name,limit,checksum):
        try:
            path=folder/name
            if path.is_file() and path.stat().st_size<=limit:
                with path.open('rb') as stream:
                    b=stream.read(limit+1)
                if len(b)<=limit and sha(b)==checksum:
                    return b
        except OSError:
            pass
    logo=verified('sprites/bg2_strip1.png',200000,LITE_LOGO)
    patches=verified('Infinity-texturas.zip',3100000,LITE_ZIP)
    return logo,patches

def lite_stage():
    for lib in libraries(steam_root()):
        for folder in (lib/'steamapps/workshop/content/383980').glob('*'):
            if folder.name.isdecimal() and any(stage_assets(folder)):
                return folder
    return None

def record_components(stage):
    # Keep this order in sync with Infinity.CheckComponents.
    files = ('prepare50.py', 'steam_order.py', 'paths50.py', 'artwork50.ps1',
             'Versus50/RoAPad_50.dll')
    (stage/'.orbit-components').write_text(
        ''.join(digest(stage/name)+'\n' for name in files), encoding='ascii')

def install(target,pack,expected,source=None,previous=None,orbit=False):
    source=(source or game_dir()).resolve()
    target=target.resolve()
    require(not target.is_relative_to(source), 'Choose a folder outside the original game.')
    if previous:
        previous=previous.resolve()
        require(not target.is_relative_to(previous),'Choose a folder outside the previous installation.')
        if (previous/'Versus50').is_dir():
            previous=previous/'Versus50'
    if orbit:
        require(target.name=='Rivals Infinity','Invalid Orbit destination.')
        require(not any(p.name.lower() in ('steamapps','rivalsofaether') for p in target.parents),'Choose a folder outside Steam and game saves.')
    reuse={}
    logo,patches=stage_assets(previous)
    if previous and not (logo or patches):
        for name,h in json.loads((BASE/'reuse.json').read_text()).items():
            f=previous/name
            if f.is_file() and digest(f)==h:
                reuse[name]=(f,h)
        if not ('data.win' in reuse and 'splash.png' in reuse):
            reuse.pop('data.win',None)
            reuse.pop('splash.png',None)
        require(reuse,'No compatible files. Choose another Infinity installation or use full mode.')
        print('Reused: '+str(len(reuse)))
    require(not target.exists(),'Destination exists. Choose a new folder.')
    require(powershell() and sys.version_info>=(3,10),'PowerShell 7 and Python 3.10 or newer required.')
    for lib in libraries(steam_root()):
        require(not target.resolve().is_relative_to((lib/'steamapps').resolve()),'Choose a folder outside Steam.')
    with tempfile.TemporaryDirectory() as cache, zipfile.ZipFile(get_pack(pack,expected,Path(cache))) as z:
        validate(z)
        m=json.loads(z.read('manifest.json'))
        for name,h in m['base'].items():
            require((source/name).is_file() and digest(source/name)==h,'Unsupported Steam version. File '+name)
        target.parent.mkdir(parents=True,exist_ok=True)
        require(shutil.disk_usage(target.parent).free>1600000000,'1.6 GB free space required.')
        with tempfile.TemporaryDirectory(dir=target.parent,prefix='infinity-') as tmp:
            stage=Path(tmp)/'Infinity'
            game=stage/'Versus50'
            game.mkdir(parents=True)
            (stage/'build').mkdir()
            if logo:
                (Path(tmp)/'logo.png').write_bytes(logo)
                subprocess.run([BASE.parent/'build/Atlas.exe','stage-logo',tmp],check=True)
                raw=Path(tmp)/'logo.bgra'
                require(digest(raw)==INDEX['InfinityLogo.bgra'][1],'Incompatible logo.')
                reuse['InfinityLogo.bgra']=(raw,INDEX['InfinityLogo.bgra'][1])
            if logo or patches:
                print('Textures: '+str(int(bool(logo))+15*int(bool(patches))))
            for name,(f,h) in reuse.items():
                shutil.copyfile(f,game/name)
                require(digest(game/name)==h,'Previous installation changed during setup.')
            for name in m['base']:
                if name in reuse:
                    continue
                shutil.copyfile(source/name,game/name)
                require(digest(game/name)==m['base'][name],'Steam changed the game during setup.')
            for f in ('steam_order.py','paths50.py','prepare50.py','artwork50.ps1','LICENSE','build/Infinity.exe'):
                shutil.copyfile(BASE.parent/f,stage/f)
            shutil.copyfile(BASE.parent/'build/RoAPad_50.dll',game/'RoAPad_50.dll')
            exe=game/'RivalsofAether.exe'
            data=exe.read_bytes()
            for provider in ('xinput1_3.dll','xinput1_4.dll'):
                for enc in ('ascii','utf-16-le'):
                    data=data.replace((provider+'\0').encode(enc),'RoAPad_50.dll\0'.encode(enc))
            require(sha(data)==m['exe'],'Unsupported controller version.')
            exe.write_bytes(data)
            for f in ('InfinityLogo.bgra','Nebula.bank','Infinity.ico'):
                if f not in reuse:
                    (game/f).write_bytes(z.read(f))
            for lang,changes in m['locale'].items():
                f=game/('LOC_'+lang+'.txt')
                lines=f.read_bytes().splitlines(keepends=True)
                for idx,replacement in changes:
                    lines[idx]=replacement.encode()
                f.write_bytes(b''.join(lines))
            if patches:
                import io
                with zipfile.ZipFile(io.BytesIO(patches)) as tex:
                    require(set(tex.namelist())=={f for f in INDEX if f.endswith('.delta')},'Missing textures.')
                    graphics(game,z,m,Path(tmp),tex)
            elif 'data.win' not in reuse:
                graphics(game,z,m,Path(tmp))
            for g,entries in m['groups'].items():
                f=game/f'audiogroup{g}.dat'
                if f.name in reuse:
                    continue
                changes = {i:z.read(f'sound/{g}-{i}') for i in entries}
                f.write_bytes(group(f.read_bytes(),changes))
            # The six example mods remain in their authors' Workshop folders.
            root = workshop(steam_root())
            if any((root / item / 'sprites').is_dir() for item in
                   ('1869814191','2108835464','2058032269','2003067816','2249417003','2934718204')):
                try:
                    subprocess.run([BASE.parent/'build/Title.exe',root,Path(tmp)/'title.bin'],check=True,timeout=60)
                    (Path(tmp)/'title.bin').rename(game/'breathing.bin')
                except (OSError,subprocess.SubprocessError):
                    print('Optional title art unavailable. Keeping the default.')
            if orbit:
                record_components(stage)
            subprocess.run([stage/'build/Infinity.exe','--check'],check=True)
            (stage/'README.txt').write_text('Joaquin Maker · Infinity beta. Open build/Infinity.exe with Steam running and Rivals in windowed mode. Requires Workshop fighters. To uninstall, close the game and remove only this folder.',encoding='utf-8-sig')
            if orbit:
                subprocess.run([sys.executable,'-I','-S','-B','-X','utf8',stage/'prepare50.py'],cwd=stage,check=True)
                (stage/'.orbit-v1').write_text('JM Studios / Infinity / local',encoding='ascii')
            import time
            for attempt in range(9):
                try:
                    stage.rename(target)
                    break
                except PermissionError:
                    if attempt==8 or target.exists():
                        raise
                    time.sleep(0.35)
    print(target/'build/Infinity.exe')

if __name__=='__main__':
    try:
        install(Path(sys.argv[1]).resolve(),Path(sys.argv[2]).resolve(),sys.argv[3])
    except Exception as e:
        print(str(e),file=sys.stderr)
        sys.exit(1)
