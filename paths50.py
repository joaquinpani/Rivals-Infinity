from pathlib import Path
import os,re,winreg

def powershell():
    raw=os.environ.get('INFINITY_PWSH')
    if raw:
        path=Path(raw)
        if path.is_absolute() and path.name.lower()=='pwsh.exe' and path.is_file():
            return str(path)
        raise ValueError('Invalid PowerShell location.')
    for folder in os.get_exec_path():
        path=Path(folder)/'pwsh.exe'
        if path.is_absolute() and path.is_file():
            return str(path)
    raise ValueError('PowerShell 7 not found.')

def steam_root():
    value=os.environ.get('INFINITY_STEAM')
    if value:return Path(value)
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER,r'Software\Valve\Steam') as k:
            return Path(winreg.QueryValueEx(k,'SteamPath')[0])
    except OSError:
        return Path(os.environ.get('ProgramFiles(x86)',r'C:\Program Files (x86)'))/'Steam'
def libraries(base):
    result=[base]
    file=base/'steamapps/libraryfolders.vdf'
    if file.is_file():
        for v in re.findall(r'"path"\s*"([^"]+)"',file.read_text(encoding='utf-8-sig',errors='replace')):
            p=Path(v.replace('\\\\','\\'))
            if p.is_absolute() and p not in result:result.append(p)
    return result
def workshop(base):
    roots=libraries(base)
    relative=Path('steamapps/workshop/content/383980')
    return next((root/relative for root in sorted(roots,key=lambda p:not (p/'steamapps/appmanifest_383980.acf').is_file()) if (root/relative).is_dir()),base/relative)

