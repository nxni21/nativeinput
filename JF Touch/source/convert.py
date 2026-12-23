from pathlib import Path
import re
from collections import defaultdict
root=Path.home()/'.local/share/PengVIn/current/source'
default=defaultdict(list)
for line in (root/'config/key-binds.rdr2.txt').read_text().splitlines():
    a,sep,v=line.partition('#')[0].partition('=')
    if sep: default[a.strip()].append(v.strip())
names=dict(zip('MoveUp MoveDown MoveLeft MoveRight RT LT A LS X Y B RB LB RS View Menu DpadUp DpadDown DpadLeft DpadRight'.split(),
    'MOVE_FORWARD MOVE_BACK MOVE_LEFT MOVE_RIGHT PAD_R2 PAD_L2 PAD_CROSS PAD_L3 PAD_SQUARE PAD_TRIANGLE PAD_CIRCLE PAD_R1 PAD_L1 PAD_R3 PAD_VIEW PAD_OPTIONS PAD_DPAD_UP PAD_DPAD_DOWN PAD_DPAD_LEFT PAD_DPAD_RIGHT'.split()))
alias=dict(zip('Mouse1 Mouse2 Mouse3 Up Down Left Right 0x14'.split(),'LeftClick RightClick MiddleClick ArrowUp ArrowDown ArrowLeft ArrowRight CapsLock'.split()))
profile=dict(default)
extra=[]
count=0
for line in Path('native-bindings.ini').read_text().splitlines():
    a,sep,v=line.partition('#')[0].partition('=')
    if not sep: continue
    a,v=a.strip(),v.strip()
    if a.startswith('Axis INPUT_VEH_') and a.endswith('_ONLY'):
        a=a[5:]
        v=v.split(',')[int(a.endswith(('DOWN_ONLY','LEFT_ONLY')))].strip()
    elif a not in names and not a.startswith('INPUT_'):
        extra.append(line)
        continue
    elif a.startswith('INPUT_'): count+=1
    a=names.get(a,a).replace('INPUT_0x','0x').replace('0xE2B557A3','0xe2b557a3')
    keys,_,cond=v.partition(' @ ')
    parts=[k.strip() for k in keys.split(',')]
    old=[k.strip() for s in default[a] for k in s.split(',')]
    new=[] if cond or 'none' in parts or a.startswith(('PAD_','MOVE_')) or a=='INPUT_PHONE' else old.copy()
    for k in parts:
        if k in ('none',''): continue
        key=alias.get(k,k)
        matches=[x for x in old if re.split(r'[ !^@]',x)[0]==key]
        if cond: matches=[key+' if '+cond]
        if not matches:
            suffix=old[0][-1:] if old and old[0][-1:] in ('!','^','@') else ''
            matches=[key+suffix]
        for x in matches:
            if x not in new: new.append(x)
    profile[a]=[', '.join(new)] if new else []
for a in ['INPUT_ENTER','INPUT_VEH_EXIT']: profile[a]=['F']
for a in ['INPUT_SPECIAL_ABILITY_ACTION','INPUT_SPECIAL_ABILITY_EXIT']: profile[a]=['CapsLock']
profile['INPUT_VEH_HORN']=['E unless RICO_NITROUS, Shift if RICO_NITROUS']
for direction in ['Up','Down','Left','Right']:
    for prefix in ['INPUT_FRONTEND_', 'INPUT_GAME_MENU_']:
        action=prefix+direction.upper()
        if not any('Arrow'+direction in v for v in profile.get(action,[])):
            profile.setdefault(action,[]).append('Arrow'+direction)
# RICO supplies acceleration, braking and steering from movement itself.
# Movement keys must never appear on a second action.
moves={profile[a][0] for a in ('MOVE_FORWARD','MOVE_BACK','MOVE_LEFT','MOVE_RIGHT')}
for a,entries in profile.items():
    if a.startswith('MOVE_'): continue
    if any(re.split(r'[ !^@]',k.strip())[0] in moves for line in entries for k in line.split(',')):
        profile[a]=default.get(a,[])
out=['# Native Input 1.3.3 for PengVIn RICO',' # Edit this file with the game closed. Running convert.py replaces it.']
for a,lines in profile.items():
    out.extend(f'{a} = {v}' for v in lines)
src=(root/'crates/rico/src/keyboard_events.rs').read_text()
valid=set(re.findall(r'\(0x\w+, "(\w+)",',src))
for line in out[2:]:
    for k in line.split(' = ')[1].split(','):
        key=k.strip().split()[0].rstrip('!^@')
        assert key.lower() in valid or re.fullmatch(r'[A-Z0-9]|F(?:[1-9]|1[012])|Numpad[0-9]',key),line
from fix_bindings import normalize
Path('keys.txt').write_text(normalize('\n'.join(out)+'\n'))
Path('untranslated.txt').write_text('# Settings without a direct translation. RICO supplies its own defaults.\n'+'\n'.join(extra)+'\n')
print(count,'action rules processed,',len(out)-2,'profile lines')
