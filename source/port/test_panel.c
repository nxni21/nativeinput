#include "input.c"
#include <assert.h>
static int labels, keyRects;
static float topX, topY;
static void draw(uintptr_t u, float x, float y, pengvin_utf8_t s, float f,
                 float r, float g, float b, float a, int32_t align) {
  if (hot) {
    assert(x >= 1160 && x < 1250 && y > 685 && y < 760);
    if (s.len == 1 && s.data[0] == 'W') {
      topX = x;
      topY = y;
    }
  }
  labels++;
}
static void rect(uintptr_t u, float x, float y, float w, float h, float r,
                 float g, float b, float a, float radius) {
  if (hot) {
    assert(w == 17 && h == 17);
    keyRects++;
  }
}
static float force[5];
static int sent;
static bool invoke(uint64_t h, const uint64_t *a, size_t n, uint64_t *r,
                   size_t nr) {
  assert(h == 0x045C4FA1175DA798ULL && n == 3 && a[0] == 0);
  const char *ids[] = {"INPUT_SCRIPT_LT", "INPUT_SCRIPT_RT", "INPUT_CONTEXT_LT",
                       "INPUT_CONTEXT_RT", "INPUT_SCRIPT_RDOWN"};
  for (int i = 0; i < 5; i++)
    if (a[1] == action_id(ids[i])) {
      memcpy(&force[i], a + 2, 4);
      sent++;
      r[0] = 1;
      return true;
    }
  return false;
}
static bool prompts(uintptr_t at, uint8_t *out, size_t n) {
  uintptr_t v = 0;
  switch (at) {
  case 0x9e26800:
    v = 0x10000;
    break;
  case 0x10118:
    v = 0x20000;
    break;
  case 0x10120:
    v = 1;
    break;
  case 0x20000:
    v = 0x30000;
    break;
  case 0x30b60:
    v = 0x6335312a;
    break;
  default:
    return false;
  }
  memcpy(out, &v, n);
  return true;
}
static void toast(uintptr_t u, pengvin_utf8_t t, uint32_t ms) {}
static bool blocked;
static bool actionMemory(uintptr_t addr, uint8_t *out, size_t n) {
  const char *ids[] = {"INPUT_SCRIPT_LT",     "INPUT_SCRIPT_RT",
                       "INPUT_MINIGAME_QUIT", "INPUT_SCRIPT_LB",
                       "INPUT_SCRIPT_RB",     "INPUT_SCRIPT_RIGHT_AXIS_X"};
  uintptr_t v = 0;
  if (addr == 0x1000 + 0xab77bd8)
    v = 0x50000;
  else if (addr == 0x1000 + 0xab77bd4)
    v = 6;
  else if (addr >= 0x50000 && addr < 0x50000 + 6 * 0x160) {
    unsigned i = (addr - 0x50000) / 0x160;
    if ((addr - 0x50000) % 0x160 == 0x128)
      v = action_id(ids[i]);
    else
      v = i < 3 || (blocked && i == 5) ? 2 : 0;
  } else
    return false;
  memcpy(out, &v, n);
  return true;
}
static void exercises(void) {
  api.natives.invoke = invoke;
  api.toast = toast;
  assert(action_id("INPUT_CONTEXT_RT") == 0x07b8beaf);
  menu = false;
  api.title_base = 0x1000;
  api.memory.read = prompts;
  api.title_image_size = 0xab80000;
  touch = true;
  gymMode = 0;
  api.memory.read = actionMemory;
  assert(gymActions());
  blocked = true;
  assert(!gymActions());
  api.memory.read = prompts;
  assert(jf_input_v7(2) >> 16 == 0x807d);
  assert(binds[LOCOPEN][39] && binds[LOCCLOSE][37] && binds[LOCUP][38] &&
         binds[LOCDOWN][40]);
  mapKey(39, true);
  assert(legend);
  mapKey(37, true);
  assert(!legend);
  uintptr_t regs[18] = {0};
  regs[17] = api.title_base + 0x2323397;
  pos[0] = .77f;
  pos[1] = .26f;
  followCursor = true;
  centerMap(regs);
  assert(regs[1] == (uintptr_t)pos);
  regs[1] = 0;
  cursorMode = false;
  centerMap(regs);
  assert(!regs[1]);
  cursorMode = true;
  jf_input_v7(0);
  mapSeen = milliseconds();
  assert(mouse(0, 1, 0, 0, 0));
  assert(mouse(0, 1, 20, 10, 1));
  assert(mouse(0, 0, 0, 0, 0));
  assert(!pendingPin && panX == 20 && panY == 10 && zoomSteps == 1);
  mouse(0, 1, 0, 0, 0);
  mouse(0, 0, 0, 0, 0);
  assert(pendingPin == 13);
  pendingPin = 0;
  mapSeen = 0;
  liftTick(.016);
  assert(gymActive);
  api.title_base = 0;
  touch = false;
  liftTick(1.5);
  assert(!gymActive);
  jf_input_v7(1);
  for (int j = 0; j < 180; j++) {
    liftTick(.016);
    assert(gymActive);
  }
  jf_input_v7(0);
  liftTick(1);
  assert(!gymActive);
  key(0, 0x73, true, 0, 0);
  liftTick(.016);
  assert(gymActive);
  assert(mouse(0, 2, 0, 0, 0));
  liftTick(.016);
  assert(force[0] == .1f);
  mouse(0, 2, 0, -90, 0);
  liftTick(.016);
  assert(force[0] == 1 && force[1] == 1);
  assert((jf_input_v7(1) & 65535) == 65535);
  jf_input_v7(0);
  assert(liftMeter > 0 && liftMeter < 750);
  mouse(0, 3, 0, 125, 0);
  liftTick(.016);
  assert(force[0] == .05f && force[4] == 1);
  mouse(0, 2, 0, 150, 0);
  liftTick(.016);
  assert(force[1] == 0 && force[4] == 0);
  key(0, 'E', true, 0, 0);
  liftTick(.016);
  assert(force[4] == 1);
  mouse(0, 0, 0, 0, 0);
  liftTick(.016);
  assert(!force[4] && !force[0] && !force[1]);
  gymMode = 2;
  liftTick(.016);
  sent = 0;
  assert(!mouse(0, 2, 0, 12, 0));
  liftTick(.016);
  assert(!sent);
  puts("Grip, lift, controlled descent, drop, LMB/E and release passed");
}

static int find(const char *id) {
  for (int r = 0; r < savedRows; r++)
    if (isid(rows[r], id))
      return r;
  assert(0);
  return -1;
}
static void pressAt(int x, int y) { pointer(x - px, y - py, 1, 0); }

static unsigned tileW[5], tileH[5], created, pixels;
static uint32_t createTile(uintptr_t u, uint32_t w, uint32_t h) {
  assert(w <= 2048 && h <= 2048 && created < 4);
  tileW[++created] = w;
  tileH[created] = h;
  return created;
}
static int updateTile(uintptr_t u, uint32_t id, const uint8_t *data, size_t len,
                      uint32_t stride) {
  assert(data && len == (tileH[id] - 1) * stride + 4 * tileW[id]);
  return 1;
}
static int drawTile(uintptr_t u, uint32_t id, float x, float y, float w,
                    float h, float r, float g, float b, float a) {
  assert(tileW[id] == w && tileH[id] == h);
  pixels += w * h;
  return 1;
}
static void destroyTile(uintptr_t u, uint32_t id) {}
static bool cursorHidden, cursorFocus = true;
static int cursorCalls;
static bool cursorFocused(void) { return cursorFocus; }
static void askHidden(uintptr_t u, bool hide) {
  assert(u == 42 && hide != cursorHidden);
  cursorHidden = hide;
  cursorCalls++;
}
static void testWheelCursor(void) {
  unsigned wheel = 1u << WEAPON_TAB;
  assert(idsCtx[WEAPON_TAB] == action_id("INPUT_HUD_QUICK_SELECT_NEXT_WHEEL"));
  api.input.window_focused = cursorFocused;
  api.window.ctx = 42;
  api.window.set_cursor_hidden = askHidden;
  wheelCursor(1u << SELECT_WHEEL);
  assert(!cursorCalls);
  for (int i = 0; i < 3; i++) {
    wheelCursor(wheel);
    wheelCursor(wheel);
    assert(cursorHidden);
    wheelCursor(0);
    assert(!cursorHidden);
  }
  assert(cursorCalls == 6);
  wheelCursor((1u << SELECT_WHEEL) | (1u << SLOT_NEXT));
  assert(cursorHidden);
  menu = true;
  wheelCursor(wheel);
  menu = false;
  assert(!cursorHidden);
  phone = true;
  wheelCursor(wheel);
  phone = false;
  assert(!cursorHidden);
  wheelCursor(wheel | (1u << MAPMOVE));
  assert(!cursorHidden);
  radioStart = 123;
  wheelCursor(wheel);
  radioStart = 0;
  assert(!cursorHidden);
  wheelCursor(wheel | (1u << VEHACCEL));
  assert(cursorHidden);
  cursorFocus = false;
  wheelCursor(wheel);
  assert(!cursorHidden);
  cursorFocus = true;
  wheelCursor(wheel);
  reset();
  assert(!cursorHidden);
  api = (pengvin_host_api_t){0};
  puts("Stock wheel cursor visibility and release tests passed");
}
static bool copyIcon(uintptr_t addr, uint8_t *out, size_t n) {
  memcpy(out, (void *)addr, n);
  return true;
}
static const char *expectedClass;
static uintptr_t __attribute__((ms_abi))
inspectDefinition(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d,
                  uintptr_t e, uintptr_t arg) {
  assert(a == 1 && b == 2 && c == 3 && d == 4 && e == 5);
  IconString *node = (IconString *)((IconValue *)arg)->node;
  assert(node->length == strlen(expectedClass) &&
         !memcmp((void *)node->text, expectedClass, node->length));
  return 77;
}
static void testRingPrompt(void) {
  api.memory.read = copyIcon;
  originalDefinition = (uintptr_t)inspectDefinition;
  for (int active = 0; active < 2; active++) {
    hot = active;
    const char *names[] = {"rico:input_icons::Main_Button_1017",
                           "rico:ui.input_icons::Main_Button_1144",
                           "rico:input_icons::Main_Button_1026",
                           "rico:input_icons::Main_Button_1016",
                           "input_icons.Main_Button_12",
                           "rico:other::Main_Button_1017"};
    for (int i = 0; i < 6; i++) {
      IconString node = {
          .text = (uintptr_t)names[i], .length = strlen(names[i]), .refs = 5};
      IconValue value = {.type = 12, .node = (uintptr_t)&node};
      expectedClass = active && i < 2 ? "flash.display.Sprite" : names[i];
      assert(ringDefinition(1, 2, 3, 4, 5, (uintptr_t)&value) == 77);
      assert(node.text == (uintptr_t)names[i] && node.refs == 5 &&
             value.node == (uintptr_t)&node);
    }
  }
  hot = false;
  api.memory.read = NULL;
  originalDefinition = 0;
  puts("Hotwire-only W suppression and original icon restoration passed");
}
int main() {
  testRingPrompt();
  testWheelCursor();
  loadprofile();
  snapshot();
  assert(binds[OPENMAP]['M']);
  playing = true;
  for (int i = 0; i < 3; i++) {
    contextKey('M', true, 0);
    assert(requested);
    contextKey(27, true, 0);
    assert(!requested);
  }
  playing = false;
  unsigned pause = (1 << FRONTOK) | (1 << FRONTBACK) | (1 << FRONTUP) |
                   (1 << FRONTDOWN) | (1 << CURSOROK);
  assert(!fallback(pause, 400, 340) && !fallback(pause, 800, 210));
  assert(fallback(pause, 830, 340) == 0x3006);
  assert(fallback(1 << PLAY, 810, 0) == 0x300f);
  assert(!fallback(pause | (1 << MAPMOVE), 800, 400) &&
         !fallback(pause, 2100, 400));
  {
    float x, y;
    for (int i = 0; i < 4; i++) {
      int k = "WASD"[i];
      assert(!contextKey(k, true, 0));
      hot = true;
      assert(contextKey(k, true, 0) && moving[k]);
      hot = false;
      assert(contextKey(k, false, 0) && !moving[k]);
      ringAxes(1 << i, &x, &y);
      assert((x == (int[]){0, -1, 0, 1}[i] && y == (int[]){-1, 0, 1, 0}[i]));
    }
    ringAxes(9, &x, &y);
    assert(x > 0 && y < 0 && fabsf(x * x + y * y - 1) < .001f);
    ringAxes(15, &x, &y);
    assert(!x && !y);
    puts("Map fallback and hotwire tests passed");
  }
  int prev = owner[find("0xb8cf12de")];
  assert(visible(prev) && section[prev] == 4 && binds[RADIOPREV][9]);
  assert(!contextKey(9, true, 0));
  carMenu = true;
  settingsStart = milliseconds() - 300;
  assert(contextKey(9, true, 0) && previousUntil > milliseconds());
  assert(!contextKey('E', true, 0) && !contextKey('R', true, 0));
  settingsStart = 0;
  assert(contextKey(9, false, 0));
  assert(!contextKey(9, true, 0));
  sel = prev;
  slot = 0;
  changeBinding(REPLACE, "K");
  snapshot();
  assert(!binds[RADIOPREV][9] && binds[RADIOPREV]['K']);
  radioStart = milliseconds() - 300;
  assert(contextKey('K', true, 0) && contextKey('K', false, 0));
  radioStart = 0;
  changeBinding(RESET, "");
  snapshot();
  assert(binds[RADIOPREV][9]);
  sel = 0;
  puts("Vehicle previous option, remap and release tests passed");
  assert(radioStep(1) == 1 && radioStep(-1) == -1);
  radioStart = 1000;
  carMenu = true;
  assert(!radioScroll(1100, 1));
  assert(radioScroll(1200, 1) && radioAxis == 1);
  assert(!radioScroll(1300, 0) && !radioAxis);
  assert(radioScroll(1400, -1) && radioAxis == -1);
  radioStart = 0;
  assert(!radioScroll(1410, 1) && !radioAxis);
  carMenu = false;
  int standard = size;
  printf("Profile lines %d, standard %d, all %d, caps %d\n", savedRows - 2,
         standard, count, LEN(caps));
  assert(safe && size > 80 && size <= 180 && LEN(caps) == 104);
  int focusAction = owner[find("INPUT_SPECIAL_ABILITY_ACTION")];
  assert(focusAction && !strcmp(names[focusAction], "Focus mode / Action") &&
         uses(focusAction, "CapsLock"));
  assert(!owner[find("INPUT_SPECIAL_ABILITY")] &&
         !owner[find("INPUT_SPECIAL_ABILITY_EXIT")]);
  for (int i = 1; i <= count; i++)
    assert(strcmp(names[i], "Focus mode / Toggle"));
  puts("Focus Action retained, Toggle absent from catalog");
  for (int r = 2; r < savedRows; r++) {
    if (isid(rows[r], "INPUT_SPECIAL_ABILITY") ||
        isid(rows[r], "INPUT_SPECIAL_ABILITY_EXIT"))
      continue;
    assert(owner[r] && def[r] >= 0);
    assert(!strcmp(rows[r], defaults[def[r]]));
  }
  for (int i = 1; i <= count; i++)
    assert(!strstr(names[i], "0x") && !strchr(names[i], '_'));
  hot = true;
  Surface rings = {.width = 2560, .height = 1440, .text = draw, .rect = rect};
  for (int i = 0; i < 4; i++)
    snprintf(cue[i], 24, "%s", label(primary[dirs[i]]));
  overlay(0, &rings);
  assert(labels == 4 && keyRects == 4);
  float startX = topX, startY = topY;
  ringMask = 9;
  usleep(75000);
  overlay(0, &rings);
  assert(topX > startX && topY < startY);
  ringMask = 6;
  usleep(75000);
  overlay(0, &rings);
  assert(topX < startX && topY > startY);
  ringMask = 0;
  usleep(140000);
  overlay(0, &rings);
  assert(fabsf(topX - startX) <= 1 && fabsf(topY - startY) <= 1);
  puts("WASD diagonal movement and recentering passed");
  hot = false;
  labels = 0;
  menu = true;
  Surface o = {.width = 1920, .height = 1080, .text = draw, .rect = rect};
  overlay(0, &o);
  assert(visible(owner[find("INPUT_MAP_MENU_RIGHT")]) &&
         visible(owner[find("0x7b247722")]));
  assert(uses(owner[find("0x7b247722")], "G") &&
         uses(owner[find("INPUT_ENTER")], "F"));
  assert(owner[find("0x7b247722")] != owner[find("0x0dfbe25b")]);
  assert(owner[find("INPUT_MAP_MENU_OPTION")] !=
         owner[find("INPUT_MAP_MENU_EXTRA_OPTION")]);
  assert(labels > 100 && nhits == 111);
  for (int j = 0; j < 4; j++) {
    char k[2] = {"WASD"[j], 0};
    choose(k);
    assert(total == 2 && movement(sel));
  }
  pressAt(823, 341);
  assert(!strcmp(selected, "Space") && total > 7);
  int target = detail[1];
  pressAt(915, 469);
  assert(sel == target);
  pressAt(730, 446);
  assert(!strcmp(selected, "LeftClick"));
  int trunk = owner[find("0x55b98c7d")];
  int equip = owner[find("0xca856cec")],
      cycle = owner[find("INPUT_SELECT_NEXT_WHEEL")];
  assert(visible(trunk) && uses(trunk, "F") && uses(equip, "E") &&
         uses(cycle, "R") && !uses(cycle, "E"));
  assert(owner[find("INPUT_HUD_QUICK_SELECT_NEXT_WHEEL")] == cycle);
  jump(trunk);
  changeBinding(REPLACE, "L");
  assert(uses(trunk, "L") &&
         strstr(rows[find("INPUT_OPEN_VEHICLE_TRUNK_MENU")], "= Tab"));
  changeBinding(RESET, "");
  jump(owner[find("INPUT_OPEN_VEHICLE_TRUNK_MENU")]);
  assert(keyCount[sel] == 1 && uses(sel, "Tab"));
  changeBinding(REPLACE, "J");
  assert(strstr(rows[find("0xc294bf44")], "= J"));
  changeBinding(RESET, "");
  jump(cycle);
  changeBinding(REPLACE, "E");
  assert(uses(equip, "R") && uses(cycle, "E"));
  changeBinding(RESET, "");
  assert(uses(equip, "E") && uses(cycle, "R"));
  jump(equip);
  changeBinding(REPLACE, "R");
  assert(uses(equip, "R") && uses(cycle, "E"));
  changeBinding(REPLACE, "E");
  assert(uses(cycle, "R"));
  changeBinding(REPLACE, "L");
  assert(strstr(rows[find("0xca856cec")], "L if RICO_WEAPON_WHEEL_OPEN"));
  assert(strstr(rows[find("0xCA856CEC")], "R unless RICO_WEAPON_WHEEL_OPEN"));
  changeBinding(RESET, "");
  strcpy(query, "PUT ON");
  filter();
  assert(sel == equip);
  jump(owner[find("INPUT_MAP")]);
  assert(uses(sel, "M") && uses(sel, "F1") && owner[find("PAD_VIEW")] != sel);
  int fire = owner[find("INPUT_ATTACK")];
  jump(fire);
  changeBinding(REPLACE, "W");
  assert(strstr(info, "Movement") && uses(sel, "LeftClick"));
  changeBinding(REPLACE, "J");
  assert(strstr(rows[find("INPUT_ATTACK")], "INPUT_ATTACK = J"));
  assert(strstr(rows[find("PAD_R2")], "= J"));
  assert(strstr(rows[find("INPUT_VEH_ATTACK")], "LeftClick"));
  changeBinding(RESET, "");
  assert(!changed[sel]);
  pressAt(42, 120);
  for (char *s = "PHONE"; *s; s++)
    panelkey(*s);
  assert(size >= 3 && contains(names[sel], "phone"));
  pressAt(355, 232 + rowY[sel] + 15);
  assert(edit);
  panelkey('J');
  assert(strstr(rows[find("INPUT_PHONE")], "J^"));
  changeBinding(RESET, "");
  int hand = owner[find("INPUT_VEH_HANDBRAKE")];
  jump(hand);
  assert(num[hand] == 2);
  int y = 232 + rowY[hand] - offset + 19;
  pressAt(425, y);
  assert(edit && slot == 1);
  panelkey('K');
  assert(uses(sel, "K") &&
         strstr(rows[find("INPUT_VEH_HANDBRAKE_ALT")], "Space, K"));
  pointer(425 - px, y - py, 2, 0);
  assert(!uses(sel, "K") && uses(sel, "Space"));
  pressAt(540, y);
  assert(!keyCount[sel]);
  pressAt(509, y);
  assert(uses(sel, "Space") && !changed[sel]);
  jump(owner[find("INPUT_VEH_HORN")]);
  slot = 1;
  changeBinding(REPLACE, "P");
  assert(strstr(rows[find("INPUT_VEH_HORN")],
                "E unless RICO_NITROUS, P if RICO_NITROUS"));
  changeBinding(RESET, "");
  pressAt(410, 81);
  assert(tab == 3);
  pressAt(450, 150);
  assert(advanced && size == count);
  pressAt(52, 80);
  assert(tab == 0);
  for (int r = 2; r < savedRows; r++)
    if (owner[r])
      assert(!strcmp(rows[r], defaults[def[r]]));
  for (int i = 1; i <= count; i++) {
    jump(i);
    overlay(0, &o);
    assert(sel == i);
  }
  for (int j = 1; j <= 4; j++) {
    tab = j;
    overlay(0, &o);
  }
  tab = 0;
  tab = 1;
  pressAt(420, 160);
  assert(step == 150);
  pressAt(530, 162);
  assert(step == 70);
  pressAt(421, 302);
  assert(opacity == 100);
  pressAt(530, 302);
  assert(opacity == 90);
  tab = 0;
  for (int i = 1; i <= count; i++) {
    jump(i);
    if (keyCount[i] == 1) {
      slot = 1;
      changeBinding(REPLACE, "F12");
      assert(uses(i, "F12"));
    }
    changeBinding(CLEAR, "");
    assert(keyCount[i] == 0);
    changeBinding(RESET, "");
    assert(keyCount[i] > 0 && !changed[i]);
  }
  jump(owner[find("INPUT_SCRIPT_RDOWN")]);
  changeBinding(REPLACE, "F");
  snapshot();
  assert(binds[LIFT]['F'] && !binds[LIFT]['E']);
  changeBinding(RESET, "");
  snapshot();
  exercises();
  menu = true;
  pengvin_overlay_t hd = {.width = 2560,
                          .height = 1440,
                          .canvas_create = createTile,
                          .canvas_update = updateTile,
                          .canvas_draw = drawTile,
                          .canvas_destroy = destroyTile};
  overlay(0, &hd);
  assert(created == 2 && pixels == 2560 * 1440);
  created = pixels = 0;
  hd.width = 3840;
  hd.height = 2160;
  overlay(0, &hd);
  assert(created == 4 && pixels == 3840 * 2160);
  puts("Native 1440p, 4K tiles and vehicle radio tests passed");
  puts("Profile grouping, UI navigation, conditional bindings, slot edits and "
       "resets passed");
}
