"""Refresh only the local Versus50 roster before launch."""
from pathlib import Path
import os
portable=Path(os.environ['LOCALAPPDATA'])/'JM Studios/Orbit/tools/PowerShell-7.7.1'
if (portable/'pwsh.exe').is_file():
    os.environ['PATH']=str(portable)+os.pathsep+os.environ['PATH']
import json,hashlib,subprocess,sys,tempfile,time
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

def snapshot(file):
    original=file.read_bytes()
    rows=roster(file)
    data=json.dumps(rows,ensure_ascii=False,indent=1).encode()
    h=hashlib.sha256(data)
    h.update((BASE/'artwork50.ps1').read_bytes())
    for r in rows:
        for key in ('file','icon','victory'):
            img=Path(r[key])
            if not img.is_file():raise ValueError(f"Missing {img.name} in {r['name']} ({r['id']}).")
            raw=img.read_bytes()
            if not raw.startswith(b'\x89PNG\r\n\x1a\n') or b'IEND' not in raw:
                raise ValueError(f"Incomplete image in {r['name']}: {img.name}")
            h.update(hashlib.sha256(raw).digest())
    if file.read_bytes()!=original:raise ValueError('Steam is updating subscriptions.')
    return rows,data,h.hexdigest()

def layout(rows):
    return ''.join(str(t['index'])+'\n' for t in rows).encode('ascii')

def assets(n):
    return ['outfits.bin']+[f'{key}{i}.bmp' for i in range((n+49)//50) for key in ('page','cpu','focus','duel')]

def valid(folder,rows,data):
    try:
        return ((folder/'cards.json').read_bytes()==data and
                (folder/'order50.txt').read_bytes()==layout(rows) and
                (folder/'icons50.bin').stat().st_size==900*len(rows) and
                (folder/'outfits.bin').stat().st_size==102*72*4*len(rows) and
                all((folder/key).stat().st_size>54 for key in assets(len(rows))))
    except OSError:return False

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
    key=out/'catalog.sha256'
    if force or not key.exists() or key.read_text()!=stamp or not valid(out,rows,data):
        with tempfile.TemporaryDirectory(dir=out.parent,prefix='catalog-') as d:
            stage=Path(d)
            roster_file=stage/'cards.json'
            roster_file.write_bytes(data)
            subprocess.run(['pwsh','-NoProfile','-File',str(BASE/'artwork50.ps1'),'-Output',d,'-Roster',str(roster_file)],cwd=BASE,check=True)
            (stage/'order50.txt').write_bytes(layout(rows))
            if not valid(stage,rows,data):raise ValueError('Incomplete roster.')
            if snapshot(file)[2]!=stamp:raise ValueError('Steam changed the roster during loading.')
            previous=json.loads((out/'cards.json').read_bytes()) if (out/'cards.json').exists() else []
            (stage/'Positions.txt').write_text(report(rows,previous),encoding='utf-8-sig')
            (stage/key.name).write_text(stamp)
            key.write_text('updating')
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
