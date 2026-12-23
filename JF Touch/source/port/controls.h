// Snapshot of the profile used by RICO at startup. Both reload on restart.
enum Shortcut {
  PANEL,
  TRACK,
  GYM,
  STEER,
  GRIP,
  PUSH,
  LIFT,
  LEFTKEY,
  RIGHTKEY,
  MAP_CONFIRM,
  LOCUP,
  LOCDOWN,
  LOCOPEN,
  LOCCLOSE,
  MAPEXIT,
  RECENTER,
  FORWARD,
  BACK,
  OPENMAP,
  RADIOKEY,
  VEHSETTINGS,
  RADIOUP,
  RADIODOWN,
  RADIOPREV,
  NSHORT
};
static bool binds[NSHORT][256];
static int primary[NSHORT];
static unsigned char relay[256];
static atomic_bool forwarded[256], keyGrip, keySteer;
static int vk(const char *s) {
  if (!*s)
    return 0;
  if (!strcmp(s, "Esc"))
    return 27;
  for (int i = 1; i < 256; i++)
    if (!strcmp(label(i), s))
      return i;
  if (*s == 'F' && atoi(s + 1) > 0 && atoi(s + 1) <= 12)
    return 111 + atoi(s + 1);
  if (!strncmp(s, "Numpad", 6))
    return 96 + atoi(s + 6);
  const char *buttons[] = {"LeftClick", "RightClick", "MiddleClick", "Mouse4",
                           "Mouse5",    "WheelUp",    "WheelDown"};
  for (int i = 0; i < 7; i++)
    if (!strcmp(s, buttons[i]))
      return 124 + i;
  return 0;
}
static void snapshot(void) {
  const char *ids[] = {"JF_PANEL",
                       "JF_TRACK",
                       "JF_GYM",
                       "JF_STEER",
                       "JF_GRIP",
                       "JF_PUSH",
                       "INPUT_SCRIPT_RDOWN",
                       "MOVE_LEFT",
                       "MOVE_RIGHT",
                       "INPUT_MAP_MENU_ACCEPT",
                       "JF_MAP_UP",
                       "JF_MAP_DOWN",
                       "INPUT_MAP_MENU_RIGHT",
                       "0xb28245d7",
                       "INPUT_MAP_MENU_CANCEL",
                       "INPUT_MAP_MENU_LS",
                       "MOVE_FORWARD",
                       "MOVE_BACK",
                       "INPUT_MAP",
                       "INPUT_VEH_RADIO_WHEEL",
                       "INPUT_VEH_OPEN_VEHICLE_MENU",
                       "0x69cf4b1f",
                       "0x7e8db55c",
                       "0xb8cf12de"};
  memset(primary, 0, sizeof primary);
  memset(binds, 0, sizeof binds);
  memset(relay, 0, sizeof relay);
  for (int r = 0; r < savedRows; r++) {
    if (rows[r][0] == '#')
      continue;
    for (int i = 0; i < NSHORT; i++)
      if (isid(rows[r], ids[i]))
        for (int j = 0; j < keyCount[owner[r]]; j++) {
          int k = vk(keys[owner[r]][j]);
          if (k) {
            if (!primary[i])
              primary[i] = k;
            binds[i][k] = true;
          }
        }
    const char *alt = strstr(rows[r], " # alt, ");
    if (alt && !isid(rows[r], "0xb8cf12de")) {
      char code[32] = {0};
      sscanf(strstr(rows[r], " = ") + 3, "%31[^ ^!,@]", code);
      int k = vk(alt + 8);
      if (k)
        relay[k] = vk(code);
    }
  }
}
static int firstBind(int i) {
  for (int k = 1; k < 256; k++)
    if (binds[i][k])
      return k;
  return 0;
}
static bool forwardAlt(unsigned k, bool down) {
  if (!relay[k])
    return false;
  if (forwarded[k] != down &&
      api.input_ext.inject_key(api.input_ext.ctx, relay[k], down))
    forwarded[k] = down;
  return true;
}
static unsigned buttonMask(int i) {
  unsigned mask = 0;
  for (int j = 0; j < 5; j++)
    if (binds[i][124 + j])
      mask |= 1 << j;
  return mask;
}

// Optional interface with the matching RICO build. Mouse and script callbacks
// exchange atomic snapshots, never title pointers.
uint32_t jf_input_v7(uint32_t flags) {
  hostGym = flags & 1;
  hostMap = flags & 2;
  if (!hostMap)
    legend = false;
  return 0x80000000u | ((unsigned)primary[GRIP] << 16) |
         (gymActive ? gymDepth : 0);
}
static atomic_uchar locationHeld[256];
static bool mapKey(unsigned k, bool down) {
  if (!down && locationHeld[k]) {
    int out = atomic_exchange(&locationHeld[k], 0);
    api.input_ext.inject_key(api.input_ext.ctx, out, false);
    return true;
  }
  if (!hostMap && !onMap())
    return false;
  if (down) {
    if (binds[LOCOPEN][k])
      legend = true;
    if (binds[LOCCLOSE][k] || binds[MAPEXIT][k])
      legend = false;
    if (binds[RECENTER][k] || binds[FORWARD][k] || binds[BACK][k] ||
        binds[LEFTKEY][k] || binds[RIGHTKEY][k] || legend)
      followCursor = false;
  }
  if (legend) {
    unsigned out = binds[LOCUP][k] ? 38 : binds[LOCDOWN][k] ? 40 : 0;
    if (out && out != k) {
      if (down && !locationHeld[k] &&
          api.input_ext.inject_key(api.input_ext.ctx, out, true))
        locationHeld[k] = out;
      return true;
    }
    if (!out && (k == 38 || k == 40))
      return true;
  }
  return false;
}
