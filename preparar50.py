"""Actualiza únicamente el catálogo de la copia Versus50, antes de abrirla."""
from pathlib import Path
import os
portable=Path(os.environ['LOCALAPPDATA'])/'JM Studios/Orbit/tools/PowerShell-7.7.1'
if (portable/'pwsh.exe').is_file():
    os.environ['PATH']=str(portable)+os.pathsep+os.environ['PATH']
import json,hashlib,subprocess,sys,tempfile,time
from orden_steam import BASE,ROOT,STEAM,active_file,read_order,grid

def roster(file):
    result=[]
    for _,_,_,f in grid(read_order(file)):
        folder=ROOT/f.steam
        select=next((folder/n for n in ('charselect.png','portrait.png','icon.png') if (folder/n).is_file()),folder/'charselect.png')
        victory=folder/'portrait.png'
        result.append(dict(id=f.steam,name=f.name,index=f.page*4+f.row,
                           file=str(select),victory=str(victory if victory.is_file() else select),icon=str(folder/'icon.png')))
    if not result:raise ValueError('Esta cuenta no tiene luchadores descargados.')
    if sorted(r['index'] for r in result)!=list(range(1,len(result)+1)) or len({r['id'] for r in result})!=len(result):
        raise ValueError('Lista de Steam incompleta o duplicada.')
    return result

def snapshot(file):
    original=file.read_bytes()
    rows=roster(file)
    data=json.dumps(rows,ensure_ascii=False,indent=1).encode()
    h=hashlib.sha256(data)
    h.update((BASE/'arte50.ps1').read_bytes())
    for r in rows:
        for key in ('file','icon','victory'):
            img=Path(r[key])
            if not img.is_file():raise ValueError(f"Falta {img.name} en {r['name']} ({r['id']}).")
            raw=img.read_bytes()
            if not raw.startswith(b'\x89PNG\r\n\x1a\n') or b'IEND' not in raw:
                raise ValueError(f"Imagen incompleta en {r['name']}: {img.name}")
            h.update(hashlib.sha256(raw).digest())
    if file.read_bytes()!=original:raise ValueError('Steam está actualizando las suscripciones.')
    return rows,data,h.hexdigest()

def layout(rows):
    return ''.join(str(t['index'])+'\n' for t in rows).encode('ascii')

def assets(n):
    return ['trajes.bin']+[f'{key}{i}.bmp' for i in range((n+49)//50) for key in ('pagina','cpu','foco','duelo')]

def valid(folder,rows,data):
    try:
        return ((folder/'fichas.json').read_bytes()==data and
                (folder/'orden50.txt').read_bytes()==layout(rows) and
                (folder/'iconos50.bin').stat().st_size==900*len(rows) and
                (folder/'trajes.bin').stat().st_size==102*72*4*len(rows) and
                all((folder/key).stat().st_size>54 for key in assets(len(rows))))
    except OSError:return False

def report(rows,previous):
    prev={m['id']:m for m in previous}
    current={m['id'] for m in rows}
    lines=[f"{len(rows)} luchadores en {(len(rows)+49)//50} páginas"]
    for i,m in enumerate(rows):
        if m["id"] not in prev:
            lines.append(f"Nuevo · {m['name']} · página {i//50+1}, fila {i%50//10+1}, columna {i%10+1}")
    lines.extend("Baja · "+m['name'] for m in previous if m['id'] not in current)
    lines.append("")
    lines.append("Personaje · ID de Workshop · Galería (página/fila/columna) · Rivals (página/fila)")
    for i,m in enumerate(rows):
        j=m['index']
        lines.append(f"{m['name']} · {m['id']} · {i//50+1}/{i%50//10+1}/{i%10+1} · {j//4+1}/{j%4+1}")
    return "\n".join(lines)+"\n"

def prepare(file,out=BASE/'Versus50',force=False):
    rows,data,stamp=snapshot(file)
    n=len(rows)
    out.mkdir(exist_ok=True)
    key=out/'catalogo.sha256'
    if force or not key.exists() or key.read_text()!=stamp or not valid(out,rows,data):
        with tempfile.TemporaryDirectory(dir=out.parent,prefix='catalogo-') as d:
            stage=Path(d)
            lista=stage/'fichas.json'
            lista.write_bytes(data)
            subprocess.run(['pwsh','-NoProfile','-File',str(BASE/'arte50.ps1'),'-Destino',d,'-Lista',str(lista)],cwd=BASE,check=True)
            (stage/'orden50.txt').write_bytes(layout(rows))
            if not valid(stage,rows,data):raise ValueError('Catálogo incompleto.')
            if snapshot(file)[2]!=stamp:raise ValueError('Steam cambió la lista durante la carga.')
            previous=json.loads((out/'fichas.json').read_bytes()) if (out/'fichas.json').exists() else []
            (stage/'Posiciones.txt').write_text(report(rows,previous),encoding='utf-8-sig')
            (stage/key.name).write_text(stamp)
            key.write_text('actualizando')
            for name in [*assets(n),'iconos50.bin','orden50.txt','fichas.json','Posiciones.txt',key.name]:
                (stage/name).replace(out/name)
        print('Catálogo actualizado desde Workshop')
    print(n,'luchadores',(n+49)//50,'paginas')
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
