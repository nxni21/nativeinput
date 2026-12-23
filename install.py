#!/usr/bin/env python3
"""Install the JF native mod in PengVIn's selected mods folder."""
from pathlib import Path
import hashlib, json, re, shutil, sys, tempfile, tomllib, time
root = Path(__file__).resolve().parent
cfg = Path.home()/'.config/PengVIn'
config = cfg/'config.toml'
backup = cfg/'jf-touch-rollback'
profile = cfg/'native-input/jf-touch.txt'

def replace(p, data):
    p.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=p.parent, delete=False) as f:
        f.write(data)
    Path(f.name).replace(p)

def settings(path, section, changes):
    s = path.read_text() if path.exists() else ''
    lines = s.splitlines()
    header = '[' + section + ']'
    if not any(line.partition('#')[0].strip()==header for line in lines):
        lines.extend(['', header])
    i = next(i for i,l in enumerate(lines) if l.partition('#')[0].strip()==header)+1
    j = next((j for j in range(i,len(lines)) if lines[j].lstrip().startswith('[')),len(lines))
    for k,v in changes.items():
        lines[i:j] = [l for l in lines[i:j] if not re.match(r'^\s*'+re.escape(k)+r'\s*=',l)]
        j = next((j for j in range(i,len(lines)) if lines[j].lstrip().startswith('[')),len(lines))
        lines.insert(i,k+' = '+json.dumps(v,ensure_ascii=False))
        j+=1
    s='\n'.join(lines)+'\n'
    tomllib.loads(s)
    return s.encode()

def undo():
    plan=json.loads((backup/'plan.json').read_text())
    for i,s in enumerate(plan['files']):
        p=Path(s)
        old=backup/str(i)
        if old.exists(): replace(p,old.read_bytes())
        else: p.unlink(missing_ok=True)
    package=Path(plan['package'])
    if package.exists():shutil.move(package,backup/'installed-mod')
    backup.rename(cfg/('jf-touch-archive-'+str(time.time_ns())))
    print('Previous settings and loader restored. Your JF binding edits are kept.')

if '--restore' in sys.argv:
    if input('Close PengVIn first. Restore saved settings and loader, replacing later changes? [y/N] ').lower()=='y':undo()
    sys.exit()
data=tomllib.loads(config.read_text())
mods=Path(data['title']['mods']).expanduser()
package=mods/'jf-touch'
state=mods/'.pengvin/state.toml'
game=Path(data['game'])
dll=game/'amd_fidelityfx_loader_xbox.dll'
original=game/'amd_fidelityfx_loader_xbox_original.dll'
if backup.exists() or package.exists():sys.exit('JF Touch already present. Use --restore first.')
updates={config:settings(config,'input',dict(keyboard_mouse=True,keyboard_to_title=False,key_binds=str(profile))),
         state:settings(state,'enabled',{'jf-controls':False,'jf-touch':True})}
if not dll.is_file():sys.exit('Game folder unavailable. Check the game drive.')
if b'truekeys_dll_main' in dll.read_bytes():
    if not original.exists() or hashlib.sha256(original.read_bytes()).hexdigest()!='431bdd2e26c0c8214fd7601140eb9fe6d8a249f5000539453a9a9b6a0b7c0ee8':
        sys.exit('Unknown or missing original loader. Disable TrueKeys through its own installer first.')
    print('TrueKeys detected. This will back up its loader and switch to the original game DLL.')
    updates[dll]=original.read_bytes()
print('Enable JF Touch and RICO in', mods, 'and disable the older JF mod. Backup in',backup)
if '--check' in sys.argv:sys.exit()
if input('Close the game, PengVIn and TrueKeys first. Install? [y/N] ').lower()!='y':sys.exit()
backup.mkdir(mode=0o700)
for i,p in enumerate(updates):
    if p.exists():shutil.copy2(p,backup/str(i))
(backup/'plan.json').write_text(json.dumps(dict(files=list(map(str,updates)),package=str(package))))
try:
    if not profile.exists():replace(profile,(root/'jf-touch/keys.txt').read_bytes())
    shutil.copytree(root/'jf-touch',package)
    for p,b in updates.items():replace(p,b)
except Exception:
    undo()
    raise
print('Installed. Launch PengVIn and press F2 in game.')
