"""Read local Rivals subscriptions without changing Steam."""
from pathlib import Path
from dataclasses import dataclass
import re,json,winreg,html
BASE=Path(__file__).resolve().parent
from paths50 import steam_root,workshop
STEAM=steam_root()
ROOT=workshop(STEAM)
@dataclass(frozen=True)
class Fighter:
    steam:str
    name:str
    index:int
    page:int
    row:int

def active_file():
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER,r'Software\Valve\Steam\ActiveProcess',0,winreg.KEY_QUERY_VALUE) as key:
        uid=winreg.QueryValueEx(key,'ActiveUser')[0]
    if not isinstance(uid,int) or uid<1:raise ValueError('Sign in to Steam first')
    return STEAM/'userdata'/str(uid)/'ugc'/'383980_subscriptions.vdf'

def read_order(file):
    import sys
    if not file.is_file():raise ValueError('Steam subscription list missing. Sign in, download a fighter and launch Rivals once.')
    data=file.read_text(encoding='utf-8-sig')
    if not re.search(r'"appid"\s*"383980"',data):raise ValueError('Unsupported subscription file')
    result=[]
    for _,entry in sorted(((int(k),v) for k,v in re.findall(r'"(\d+)"\s*\{([^{}]+)\}',data))):
        fields=dict(re.findall(r'"(\w+)"\s*"([^"]*)"',entry))
        id=fields.get('publishedfileid','')
        if not id.isdigit() or fields.get('disabled_locally','0')!='0':continue
        if id=='3867554080':continue  # Infinity Lite is a stage, never a fighter.
        ini=ROOT/id/'config.ini'
        if not ini.is_file():
            print(f'Skipped Workshop item {id}: config.ini missing. Check Steam downloads.',file=sys.stderr)
            continue
        text=ini.read_text(encoding='utf-8-sig',errors='replace')
        section=re.search(r'(?ims)^\[general\]\s*(.*?)(?=^\[|\Z)',text)
        if not section:raise ValueError('Missing general section')
        kind=re.search(r'(?im)^\s*type\s*=\s*"?([0-9]+)',section[1])
        if kind and kind[1]!='0':continue
        if not kind and not (ROOT/id/'charselect.png').is_file():continue
        label=re.search(r'(?im)^\s*name\s*=\s*"?([^"\r\n]+)',section[1])
        name=label[1].strip() if label else id
        n=len(result)+1
        result.append(Fighter(id,name,-1,n//4,n%4))
    from dataclasses import replace
    ranks={r.steam:i for i,(*_,r) in enumerate(grid(result))}
    return [replace(r,index=ranks[r.steam]) for r in result]

def grid(order):
    ordered=sorted(order,key=lambda f:f.name.casefold())
    return [(i//50+1,i%50//10+1,i%10+1,r) for i,r in enumerate(ordered)]

def pages(order):
    count=len(order)//4+1
    out=[[None]*4 for _ in range(count)]
    for r in order:out[r.page][r.row]=r.index
    return out

def current_page(seen,layout):
    matches=[k for k,page in enumerate(layout) if any(i is not None for i in seen)
             and all(i is None or page[j]==i for j,i in enumerate(seen))]
    return matches[0] if len(matches)==1 else None

def verify():
    tables=[]
    for file in (STEAM/'userdata').glob('*/ugc/383980_subscriptions.vdf'):
        order=read_order(file)
        if not order:continue
        layout=pages(order)
        if len(order)==22:
            assert [r.name for r in order[:3]]==['Henry Stickmin','Madeline','Hatsune Miku']
            assert [r.name for r in order[11:15]]==['Piranha Plant','Sans DE','Slender Man','Kasane Teto']
            assert [r.index for *_,r in grid(order)]==list(range(22))
        for r in order:
            partial=[None]*4;partial[r.row]=r.index
            assert current_page(partial,layout)==r.page
            assert layout[r.page][r.row]==r.index
        print(len(order),'fighters;',len(layout),'pages verified')
        rows=''.join(f'<tr><td>{html.escape(r.name)}</td><td>{page} · {row} · {col}</td><td>{r.page+1}</td><td>{r.row+1}</td></tr>' for page,row,col,r in grid(order))
        tables.append((len(order),f'<h2>{len(order)} en Workshop</h2><table><thead><tr><th>Luchador</th><th>Galería · page, row y column</th><th>Página del juego</th><th>Fila del juego</th></tr></thead><tbody>{rows}</tbody></table>'))
    out='''<!doctype html><html lang="es"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Rivals · Selector de Workshop</title><style>body{font:16px system-ui;background:#101329;color:#f6f7ff;margin:5vw auto;padding:0 4vw;max-width:810px}h2{color:#64e3eb}table{width:100%;border-collapse:collapse;text-align:center}th,td{padding:10px;border-bottom:1px solid #393b59}th:first-child,td:first-child{text-align:left}th{color:#fada52}tbody tr:hover{background:#2b3255}</style><h1>Rivals · Selector de Workshop</h1><p>Busca el nombre en orden alfabético. Las dos últimas columns indican dónde aparece en el menú de P1. La primera row de la page 1 corresponde a Aleatorio.</p>'''
    (BASE/'Posiciones.html').write_text(out+''.join(t for n,t in sorted(tables,reverse=True))+'</html>',encoding='utf8')

if __name__=='__main__':verify()
