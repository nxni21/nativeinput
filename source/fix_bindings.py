"""Normalize JF aliases that PengVIn hashes to the same action."""
def legacy(text):
    if "INPUT_OPEN_VEHICLE_TRUNK_MENU = " in text: return text
    out=[]
    for line in text.splitlines():
        action,_,v=line.partition(' = ')
        if line=="INPUT_HUD_QUICK_SELECT_NEXT_WHEEL = E": continue
        if action=='0x7bf44e8b':
            line='INPUT_HUD_QUICK_SELECT_NEXT_WHEEL = R!'
        elif action=='0x16b3b441':
            # Digits need all three LB action IDs on their original keys.
            out.append('INPUT_OPEN_VEHICLE_TRUNK_MENU = F')
        elif action=='0xca856cec':
            # Same game action in two contexts. Keep individually editable rows.
            out.append('0xCA856CEC = R unless RICO_WEAPON_WHEEL_OPEN')
            line='0xca856cec = E if RICO_WEAPON_WHEEL_OPEN'
        elif line=='INPUT_ATTACK = LeftClick, E if INPUT_EMOTE_GREET + INPUT_OPEN_EMOTE_WHEEL':
            # There is already an unconditional LeftClick attack row.
            continue
        elif line=='PAD_VIEW = M': line='PAD_VIEW = F1'
        elif line=='INPUT_MAP = M, F1':line='INPUT_MAP = M^, F1'
        elif line=='INPUT_FRONTEND_ACCEPT = Enter, LeftClick':line='INPUT_FRONTEND_ACCEPT = Enter'
        elif line=='INPUT_GAME_MENU_ACCEPT = Enter':line='INPUT_GAME_MENU_ACCEPT = Enter^'
        elif action in '0x55b98c7d 0x23a58864 0xf2bb78bb 0xf4d1b1f8 0x47496305 0xc231bb0f 0x1fea780a 0x3f6367b0'.split() and v=='E':
            line=action+' = F'
        out.append(line)
    return '\n'.join(out)+'\n'

def version6(text):
    s=legacy(text).replace("INPUT_MAP = M^, F1","INPUT_MAP = M, F1")
    s=s.replace("INPUT_OPEN_VEHICLE_TRUNK_MENU = F\n","").replace("0x16b3b441 = ","INPUT_OPEN_VEHICLE_TRUNK_MENU = ")
    for name,alias in [('INPUT_OPEN_WHEEL_MENU','0xac4bd4f1'),('0xc294bf44','0xC294BF44'),('INPUT_OPEN_VEHICLE_TRUNK_MENU','0x16B3B441')]:
        s=s.replace(name+' = Tab, 1, 2, 3, 4',name+' = Tab\n'+alias+' = 1, 2, 3, 4')
    s=s.replace("INPUT_GAME_MENU_ACCEPT = Enter^","INPUT_GAME_MENU_ACCEPT = Enter")
    if '# JF_PANEL' not in s:
        s+='# JF_PANEL = F2\n# JF_TRACK = F3\n# JF_GYM = F4\n# JF_STEER = Mouse4\n# JF_GRIP = RightClick\n# JF_PUSH = LeftClick\n'
    return s

def update7(s):
    # Keep M on the map cancel action and split the legend shortcut into its own row.
    s=s.replace("INPUT_MAP_MENU_CANCEL = Esc, Tab if RICO_LEGEND_OPEN, M","INPUT_MAP_MENU_CANCEL = Esc, M\n0xb28245d7 = ArrowLeft if RICO_LEGEND_OPEN")
    s=s.replace("INPUT_MAP_MENU_RIGHT = Tab unless RICO_LEGEND_OPEN","INPUT_MAP_MENU_RIGHT = ArrowRight")
    s=s.replace("0x7b247722 = F","0x7b247722 = G")
    s=s.replace("INPUT_SPECIAL_ABILITY = CapsLock unless INPUT_MAP_MENU_OPTION","INPUT_SPECIAL_ABILITY = CapsLock unless INPUT_MAP_MENU_OPTION + INPUT_SPECIAL_ABILITY_EXIT")
    s=s.replace("INPUT_SPECIAL_ABILITY_ACTION = CapsLock","INPUT_SPECIAL_ABILITY_ACTION = CapsLock unless INPUT_MAP_MENU_OPTION + INPUT_SPECIAL_ABILITY_EXIT")
    s=s.replace('INPUT_SPECIAL_ABILITY_EXIT = CapsLock\n','INPUT_SPECIAL_ABILITY_EXIT = CapsLock if INPUT_SPECIAL_ABILITY_EXIT\n')
    if "JF_MAP_UP" not in s:s+="# JF_MAP_UP = ArrowUp\n# JF_MAP_DOWN = ArrowDown\n"
    return s

def normalize(text):
    return update7(version6(text))
