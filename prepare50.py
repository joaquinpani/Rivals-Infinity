"""Refresh only the local Versus50 roster before launch."""
from pathlib import Path
import stat, zlib
import json,hashlib,subprocess,sys,tempfile,time
sys.path.append(str(Path(__file__).resolve().parent))
from paths50 import powershell
from steam_order import BASE,ROOT,STEAM,active_file,read_order,grid

def roster(file):
    result=[]
    for _,_,_,f in grid(read_order(file)):
        folder=ROOT/f.steam
        select=next((folder/n for n in ('charselect.png','portrait.png','icon.png') if (folder/n).is_file()),folder/'charselect.png')
        victory=folder/'portrait.png'
        result.append(dict(id=f.steam,name=f.name,index=f.page*4+f.row,
                           file=str(select),victory=str(victory if victory.is_file() else select),icon=str(folder/'icon.png' if (folder/'icon.png').is_file() else select)))
    if not result:raise ValueError('Subscribe to a Workshop fighter and wait for Steam to finish downloading it.')
    if sorted(r['index'] for r in result)!=list(range(1,len(result)+1)) or len({r['id'] for r in result})!=len(result):
        raise ValueError('Steam roster incomplete or duplicated.')
    return result

def validate_png(raw):
    if len(raw)>16*1024*1024 or len(raw)<33 or raw[:16]!=b'\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR':
        raise ValueError('Invalid or oversized fighter image.')
    width=int.from_bytes(raw[16:20],'big')
    height=int.from_bytes(raw[20:24],'big')
    if not (0<width<=8192 and 0<height<=8192 and width*height<=16777216):
        raise ValueError('Fighter image dimensions exceed limits.')

def check_png_chunks(raw):
    validate_png(raw)
    view=memoryview(raw)
    pos=8
    image=False
    start=0
    parts=[]
    while pos+12<=len(view):
        size=int.from_bytes(view[pos:pos+4],'big')
        tag=raw[pos+4:pos+8]
        end=pos+8+size
        if end+4>len(view) or (pos!=8 and tag==b'IHDR'):
            raise ValueError('Invalid PNG structure.')
        if zlib.crc32(view[pos+4:end])!=int.from_bytes(view[end:end+4],'big'):
            # Some Workshop images have a broken optional ICC profile.
            # Omit only that chunk from the temporary renderer input.
            if tag==b'iCCP':
                parts.append(view[start:pos])
                start=pos=end+4
                continue
            raise ValueError('Damaged PNG chunk.')
        if tag==b'IDAT' and size:
            image=True
        if tag==b'IEND':
            if not image or size:
                raise ValueError('Incomplete PNG image.')
            return b''.join([*parts,view[start:end+4]])
        pos=end+4
    raise ValueError('Missing PNG end marker.')

def snapshot(file, artwork=None):
    original=file.read_bytes()
    rows=roster(file)
    # Store only roster metadata in the installation, never absolute Steam paths.
    public=[{k:r[k] for k in ('id','name','index')} for r in rows]
    data=json.dumps(public,ensure_ascii=False,indent=1).encode()
    h=hashlib.sha256(data)
    h.update((BASE/'artwork50.ps1').read_bytes())
    root=ROOT.resolve(strict=True)
    checked={}
    for r in rows:
        for key in ('file','icon','victory'):
            img=Path(r[key])
            if not img.is_file():raise ValueError(f"Missing {img.name} in {r['name']} ({r['id']}).")
            resolved=img.resolve(strict=True)
            if not resolved.is_relative_to(root):
                raise ValueError('Fighter artwork points outside Workshop.')
            if resolved not in checked:
                with resolved.open('rb') as stream:
                    raw=stream.read(16*1024*1024+1)
                raw=check_png_chunks(raw)
                digest=hashlib.sha256(raw).digest()
                if artwork is not None:
                    target=artwork/(digest.hex()+'.png')
                    if not target.exists():
                        with target.open('xb') as dst:
                            dst.write(raw)
                checked[resolved]=digest
            digest=checked[resolved]
            h.update(digest)
            if artwork is not None:
                r[key]=str(artwork/(digest.hex()+'.png'))
    if file.read_bytes()!=original:raise ValueError('Steam is updating subscriptions.')
    return rows,data,h.hexdigest()

def layout(rows):
    return ''.join(str(t['index'])+'\n' for t in rows).encode('ascii')

def assets(n):
    return ['outfits.bin']+[f'{key}{i}.bmp' for i in range((n+49)//50) for key in ('page','cpu','focus','duel')]

def valid(folder,rows,data):
    try:
        return ((folder/'cards.json').stat().st_size==len(data) and
                (folder/'cards.json').read_bytes()==data and
                (folder/'order50.txt').stat().st_size==len(layout(rows)) and
                (folder/'order50.txt').read_bytes()==layout(rows) and
                (folder/'icons50.bin').stat().st_size==900*len(rows) and
                (folder/'outfits.bin').stat().st_size==102*72*4*len(rows) and
                all((folder/key).stat().st_size>54 for key in assets(len(rows))))
    except OSError:return False

def previous_roster(path):
    # History is optional. A damaged cache must not prevent a fresh catalog.
    limit=16*1024*1024
    try:
        with path.open('rb') as stream:
            raw=stream.read(limit+1)
        if len(raw)>limit:return []
        rows=json.loads(raw)
        if isinstance(rows,list) and all(isinstance(r,dict) and
            isinstance(r.get('name'),str) and isinstance(r.get('id'),str) for r in rows):
            return rows
    except (OSError,ValueError,RecursionError):
        pass
    return []

def report(rows,previous):
    prev={m['id']:m for m in previous}
    current={m['id'] for m in rows}
    lines=[f"{len(rows)} fighters on {(len(rows)+49)//50} pages"]
    for i,m in enumerate(rows):
        if m["id"] not in prev:
            lines.append(f"Added · {m['name']} · page {i//50+1}, row {i%50//10+1}, column {i%10+1}")
    lines.extend("Removed · "+m['name'] for m in previous if m['id'] not in current)
    lines.append("")
    lines.append("Fighter · Workshop ID · Gallery (page/row/column) · Rivals (page/row)")
    for i,m in enumerate(rows):
        j=m['index']
        lines.append(f"{m['name']} · {m['id']} · {i//50+1}/{i%50//10+1}/{i%10+1} · {j//4+1}/{j%4+1}")
    return "\n".join(lines)+"\n"

def prepare(file,out=BASE/'Versus50',force=False):
    rows,data,stamp=snapshot(file)
    n=len(rows)
    out.mkdir(exist_ok=True)
    if out.lstat().st_file_attributes & stat.FILE_ATTRIBUTE_REPARSE_POINT:
        raise ValueError('The catalog destination must be a regular directory.')
    key=out/'catalog.sha256'
    for name in [*assets(n),'icons50.bin','order50.txt','cards.json','Positions.txt',key.name]:
        try:
            attrs=(out/name).lstat().st_file_attributes
        except FileNotFoundError:
            continue
        if attrs & (stat.FILE_ATTRIBUTE_REPARSE_POINT | stat.FILE_ATTRIBUTE_DIRECTORY):
            raise ValueError('Unexpected catalog destination: '+name)
    if force or not key.exists() or key.stat().st_size!=64 or key.read_bytes()!=stamp.encode() or not valid(out,rows,data):
        with tempfile.TemporaryDirectory(dir=out.parent,prefix='catalog-') as d:
            stage=Path(d)
            # Decode only the validated copies, even if Workshop updates mid-render.
            artwork=stage/'artwork'
            artwork.mkdir()
            render_rows,_,render_stamp=snapshot(file,artwork)
            if render_stamp!=stamp:raise ValueError('Steam changed the roster during loading.')
            roster_file=stage/'render.json'
            roster_file.write_text(json.dumps(render_rows,ensure_ascii=False),encoding='utf-8')
            (stage/'cards.json').write_bytes(data)
            subprocess.run([powershell(),'-NoLogo','-NonInteractive','-NoProfile','-File',str(BASE/'artwork50.ps1'),'-Output',d,'-Roster',str(roster_file)],cwd=BASE,check=True)
            (stage/'order50.txt').write_bytes(layout(rows))
            if not valid(stage,rows,data):raise ValueError('Incomplete roster.')
            if snapshot(file)[2]!=stamp:raise ValueError('Steam changed the roster during loading.')
            previous=previous_roster(out/'cards.json')
            (stage/'Positions.txt').write_text(report(rows,previous),encoding='utf-8-sig')
            (stage/key.name).write_text(stamp)
            pending=stage/'pending'
            pending.write_text('updating')
            pending.replace(key)
            for name in [*assets(n),'icons50.bin','order50.txt','cards.json','Positions.txt',key.name]:
                (stage/name).replace(out/name)
        print('Workshop roster updated')
    print(n,'fighters',(n+49)//50,'pages')
    return rows

if __name__=='__main__':
    f=max(STEAM.glob('userdata/*/ugc/383980_subscriptions.vdf'),key=lambda p:p.stat().st_size) if '--local' in sys.argv else active_file()
    for attempt in range(5):
        try:
            prepare(f,force='--force' in sys.argv)
            break
        except (ValueError,OSError) as e:
            print(e,flush=True)
            if attempt==4:raise
            time.sleep(2)
