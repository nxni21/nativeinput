"""Regenerate with python3 catalog.py ~/Downloads/jf-pc-native-controls."""
import re,sys,json
from pathlib import Path
root=Path(sys.argv[1])/'crates/larp-hle'
src=root/'src/settings'
kb=(src/'panel/keyboard.rs').read_text()
labels=dict(re.findall(r'^(bind-[\w-]+) = (.*)',(root/'i18n/en/menu.ftl').read_text(),re.M))
q=lambda x:json.dumps(x,ensure_ascii=False)
alias=dict(zip('MoveUp MoveDown MoveLeft MoveRight RT LT A LS X Y B RB LB RS View Menu DpadUp DpadDown DpadLeft DpadRight CameraView MouseSteer GymTap BlinkerLeft BlinkerRight'.split(),
'MOVE_FORWARD MOVE_BACK MOVE_LEFT MOVE_RIGHT PAD_R2 PAD_L2 PAD_CROSS PAD_L3 PAD_SQUARE PAD_TRIANGLE PAD_CIRCLE PAD_R1 PAD_L1 PAD_R3 PAD_VIEW PAD_OPTIONS PAD_DPAD_UP PAD_DPAD_DOWN PAD_DPAD_LEFT PAD_DPAD_RIGHT SWITCH_CAMERA JF_STEER JF_PUSH VEH_INDICATOR_LEFT VEH_INDICATOR_RIGHT'.split()))
lines=Path('../keys.txt').read_text().replace('# JF_', 'JF_').splitlines()
def idof(l):return l.partition(' = ')[0].removeprefix('INPUT_')
ids=list(dict.fromkeys(idof(l) for l in lines if ' = ' in l and not l.lstrip().startswith('#')))
table={}
def group(sec,name,keys,extra=0):
 for k in keys.split():
  if k in ids:table[k]=(sec,name,extra)
rows=(src/'binds.rs').read_text().split('const ROWS:')[1].split('const HIDDEN')[0]
for name,s,keys in re.findall(r'\(\s*"(bind-[^"]+)",\s*(\w+),\s*(?:None|Some\([01]\)),\s*&\[([^\]]+)\]',rows):
 section='- GENERAL MOVE COMBAT VEHICLE CAR AIR CHUTE PHONE LAB'.split().index(s)
 names=[alias.get(a,a.removeprefix('INPUT_').replace('0xE2B557A3','0xe2b557a3')) for a in re.findall(r'"([^"]+)"',keys)]
 group(section,' '.join(labels[name].split()),' '.join(names))
# PengVIn-specific aliases. Group by meaning, never by the key alone.
for line in Path('groups.txt').read_text().splitlines():
 if not line or line.startswith('#'):continue
 s,name,keys=line.split('|');group(abs(int(s)),name,keys,int(s.startswith('-')))
# Internal rules prevent RICO from assigning an unbound focus chord to L3.
for k in ("SPECIAL_ABILITY","SPECIAL_ABILITY_EXIT"):
 table.pop(k,None)
 if k in ids:ids.remove(k)
for i,k in enumerate(ids):
 if k not in table:
  print(k,end=' ')
  sec=6 if k.startswith(('VEH_FLY','VEH_PLANE')) else 4 if k.startswith('VEH') else 3 if k.startswith(('MELEE','WEAPON','INTERACT_LOCKON')) else 1
  group(sec,k.replace('_',' ').capitalize(),k,1)
print()
special=set(Path('specialized.txt').read_text().splitlines())
for key,(sec,name,extra) in table.items():
 table[key]=(sec,name,int(extra or name in special))
with open('catalog.h','w') as out:
 def emit(s):print(s,file=out)
 emit('// Generated from JF settings/binds.rs, English menu.ftl and panel/keyboard.rs.\nstatic const struct definition {const char *id,*name;int section,extra;} catalog[]={')
 for k,(sec,name,extra) in sorted(table.items(),key=lambda pair:(pair[1][0],0 if pair[1][1]=="Open map" else 1 if pair[1][1].startswith("Map /") else 2)):
  original=next(l.partition(' = ')[0] for l in lines if idof(l)==k)
  emit('{%s,%s,%d,%d},'%(q(original),q(name),sec,extra))
 emit('};\nstatic const char *defaults[]={')
 for l in lines:
  if ' = ' in l and not l.lstrip().startswith('#'):emit(q(l)+',')
 emit('};\nstatic const struct keycap {const char *key,*mark;float x,y,w,h;} caps[]={')
 def cap(key,mark,x,y,w,h):emit('{%s,%s,%.2f,%.2f,%.2f,%.2f},'%(q(key),q(mark),x,y,w,h))
 for vk,m,x,y,w,h in re.findall(r'\((0x\w+), "([^"]+)", ([\d.]+), ([\d.]+), ([\d.]+), ([\d.]+)\)',kb):
  v=int(vk,16);m=re.sub(r'\\u\{(\w+)\}',lambda t:chr(int(t[1],16)),m)
  k={20:'CapsLock',45:'Insert',46:'Delete',33:'PageUp',34:'PageDown',37:'ArrowLeft',38:'ArrowUp',39:'ArrowRight',40:'ArrowDown'}.get(v,m)
  if 96<=v<=105:k='Numpad'+m
  cap(k,m.removeprefix('Num '),620+38*float(x),124+38*float(y),38*float(w)-3,38*float(h)-3)
 for r,(chars,start) in enumerate(zip(['`1234567890-=','QWERTYUIOP[]',"ASDFGHJKL;'",'ZXCVBNM,./'],[0,1.5,1.75,2.25])):
  for j,c in enumerate(chars):
   key=dict(zip("`-=[];',./","Backquote Minus Equals LeftBracket RightBracket Semicolon Quote Comma Period Slash".split())).get(c,c)
   cap(key,c,620+38*(start+j),124+38*(r+1.25),35,35)
 cap('Backslash',chr(92),1133,209.5,54,35)
 emit('};')
