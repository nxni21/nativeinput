// Read RICO's action contexts on the input poll, including while scripts pause.
enum Context {
  PLAY,
  MAPMOVE,
  MAPOK,
  FRONTOK,
  FRONTBACK,
  GAMEOK,
  FRONTUP,
  FRONTDOWN,
  CURSOROK,
  HOTX,
  HOTY,
  VEHACCEL,
  RADIOAXIS,
  WEAPON_TAB,
  SELECT_WHEEL,
  SLOT_NEXT,
  SLOT_PREV,
  NCTX
};
static const uint32_t idsCtx[NCTX] = {
    0x8fd015d8, 0x6140af6c, 0x8dddc16e, 0xc7b5340a, 0x156f7119, 0x43dbf61f,
    0x6319db71, 0x05ca7c52, 0x9d2aea88, 0xf742c141, 0xd155cccb, 0x5b9fd4e2,
    0x69cf4b1f, 0x7bf44e8b, 0x77e56fb3, 0xe71f89b8, 0x93d6723f};
#define GET(a, v) read_title((a), (uint8_t *)&(v), sizeof(v))
#define BIT(i) (1u << (i))
static unsigned contexts(void) {
  static uintptr_t table, slot[NCTX];
  static uint32_t count;
  uintptr_t a;
  uint32_t n;
  if (!api.title_base || !api.memory.read || api.title_image_size < 0xab7b118 ||
      !GET(api.title_base + 0xab77bd8, a) || !a ||
      !GET(api.title_base + 0xab77bd4, n) || !n || n > 0x4000)
    return 0;
  if (a != table || n != count) {
    table = 0;
    memset(slot, 0, sizeof slot);
    for (unsigned i = 0; i < n; i++) {
      uintptr_t row = a + i * 0x160;
      uint32_t id;
      if (!GET(row + 0x128, id))
        return 0;
      for (int j = 0; j < NCTX; j++)
        if (!slot[j] && id == idsCtx[j])
          slot[j] = row;
    }
    table = a;
    count = n;
  }
  unsigned bits = 0;
  for (int j = 0; j < NCTX; j++) {
    uint32_t flags;
    if (slot[j] && GET(slot[j] + 0x158, flags) && (flags & 2))
      bits |= BIT(j);
  }
  return bits;
}
// Same paired device and Win64 event layout as RICO keyboard_events.rs.
typedef struct {
  uint32_t source, kind, extra;
  float value;
} PadEvent;
static bool pairedEvent(unsigned button, unsigned kind, float value) {
  uintptr_t b = api.title_base, p, node, obj, fn;
  uint8_t connected, sig[16];
  if (!b || !api.memory.read || api.title_image_size < 0xab7b118 ||
      !GET(b + 0x9ab213c, connected) || connected != 1 ||
      !GET(b + 0x9ab14d0, p) || !p || !GET(p + 8, node) || !node ||
      !GET(node, obj) || !obj || !GET(node + 8, fn) || fn != b + 0x41c94d0 ||
      !GET(fn, sig) ||
      memcmp(sig,
             "\x56\x57\x53\x48\x83\xec\x20\x48\x8d\x71\x08\x48\x89\xcb\x48\x89",
             16))
    return false;
  PadEvent e = {(button << 8) | 1, kind, 0, value};
  ((void(__attribute__((ms_abi)) *)(uintptr_t, const PadEvent *))fn)(obj, &e);
  return true;
}
static atomic_long requested;
static atomic_bool playing;
static atomic_bool moving[256];
static const int dirs[] = {FORWARD, LEFTKEY, BACK, RIGHTKEY};
// RICO also converts raw wheel events to station/item keys. Own the
// notch only during a held vehicle radio menu, and pulse right-stick Y.
static atomic_long radioStart, settingsStart;
static atomic_bool carMenu;
static atomic_int radioAxis;
static int radioPending;
static long radioEnd, radioNext;
static int radioStep(int wheel) {
  unsigned k = wheel > 0 ? 129 : 130;
  return (int)binds[RADIOUP][k] - (int)binds[RADIODOWN][k];
}
static bool radioActive(long now) {
  long start = radioStart ? radioStart : settingsStart;
  return start && now - start >= 175 && carMenu && !menu && !phone && !onMap();
}
static atomic_long previousUntil;
static atomic_bool previousOwned[256];
static bool vehiclePrevious(unsigned k, bool down, unsigned repeat) {
  if (!down)
    return atomic_exchange(&previousOwned[k], false);
  if (previousOwned[k])
    return true;
  long now = milliseconds();
  if (repeat || !binds[RADIOPREV][k] || !radioActive(now))
    return false;
  // The same key can open the weapon wheel. Only forward the menu action,
  // and own its release even when the player releases the menu key first.
  previousOwned[k] = true;
  previousUntil = now + 90;
  return true;
}
static bool radioScroll(long now, int wheel) {
  bool active = radioActive(now);
  if (!active) {
    previousUntil = 0;
    radioPending = 0;
    radioNext = 0;
  }
  if (radioAxis && (!active || now >= radioEnd)) {
    pairedEvent(0x3013, 3, 0);
    radioAxis = 0;
  }
  if (!active)
    return false;
  if (wheel) {
    radioPending += radioStep(wheel);
    if (radioPending > 4)
      radioPending = 4;
    if (radioPending < -4)
      radioPending = -4;
  }
  if (radioPending && now >= radioNext) {
    int step = radioPending > 0 ? 1 : -1;
    radioPending -= step;
    radioAxis = step;
    pairedEvent(0x3013, 3, -step);
    radioEnd = now + 90;
    radioNext = now + 160;
  }
  return wheel != 0;
}
static bool contextKey(unsigned k, bool down, unsigned repeat) {
  if (vehiclePrevious(k, down, repeat))
    return true;
  if (binds[VEHSETTINGS][k] && !repeat)
    settingsStart = down && !menu && !phone ? milliseconds() : 0;
  if (binds[RADIOKEY][k] && !repeat)
    radioStart = down && !menu && !phone ? milliseconds() : 0;
  if (!down && atomic_exchange(&moving[k], false))
    return true;
  if (!down)
    return false;
  if (!repeat) {
    if (!menu && !phone && playing && !onMap() && binds[OPENMAP][k]) {
      requested = milliseconds();
      fprintf(stderr, "JF map requested\n");
    } else
      requested = 0;
  }
  if (hot && !menu && !phone)
    for (int i = 0; i < 4; i++)
      if (binds[dirs[i]][k]) {
        moving[k] = true;
        return true;
      }
  return false;
}
static void ringAxes(unsigned mask, float *x, float *y) {
  *x = !!(mask & 8) - !!(mask & 2);
  *y = !!(mask & 4) - !!(mask & 1);
  if (*x && *y) {
    *x *= .70710678f;
    *y *= .70710678f;
  }
}
static unsigned fallback(unsigned ctx, long age, long paused) {
  if (age < 650 || age > 1750 || ctx & (BIT(MAPMOVE) | BIT(MAPOK)))
    return 0;
  if (ctx & BIT(PLAY))
    return 0x300f;
  unsigned pause = BIT(FRONTOK) | BIT(FRONTBACK) | BIT(FRONTUP) |
                   BIT(FRONTDOWN) | BIT(CURSOROK);
  if (paused >= 300 && ctx == pause)
    return 0x3006;
  return 0;
}
// RICO's Weapons/Items tab also identifies the in-car wheel where
// slot navigation is inactive. Leave pointer tracking to the stock host.
static void wheelCursor(unsigned ctx) {
  static pthread_mutex_t cursorLock = PTHREAD_MUTEX_INITIALIZER;
  static bool hidden;
  if (!api.window.set_cursor_hidden)
    return;
  bool wheel =
      (ctx & BIT(WEAPON_TAB)) ||
      ((ctx & BIT(SELECT_WHEEL)) && (ctx & (BIT(SLOT_NEXT) | BIT(SLOT_PREV))));
  pthread_mutex_lock(&cursorLock);
  bool want = wheel && !menu && !phone && !onMap() &&
              !(ctx & (BIT(MAPMOVE) | BIT(MAPOK))) && !radioStart &&
              api.input.window_focused && api.input.window_focused();
  if (want != hidden) {
    api.window.set_cursor_hidden(api.window.ctx, want);
    hidden = want;
  }
  pthread_mutex_unlock(&cursorLock);
}
static void pollOnce(unsigned buttons, int wheel) {
  static long last, pauseAt, releaseAt, attempt;
  static unsigned pressed, old;
  static bool sentPause;
  long now = milliseconds();
  if (buttons || wheel || phone || menu)
    requested = 0;
  if (now - last < 16)
    return;
  last = now;
  bool focused = api.input.window_focused && api.input.window_focused();
  unsigned ctx = focused && !menu && !phone ? contexts() : 0;
  if (!focused || menu || phone)
    settingsStart = radioStart = 0;
  wheelCursor(ctx);
  carMenu = !!(ctx & (BIT(VEHACCEL) | BIT(RADIOAXIS)));
  playing = !!(ctx & BIT(PLAY));
  bool wasHot = hot;
  hot = (ctx & BIT(HOTX)) && (ctx & BIT(HOTY)) && !(ctx & BIT(MAPMOVE));
  unsigned mask = 0;
  if (hot) {
    for (int k = 1; k < 256; k++)
      if (moving[k])
        for (int i = 0; i < 4; i++)
          if (binds[dirs[i]][k])
            mask |= 1u << i;
  } else if (old || !focused || wasHot)
    for (int k = 1; k < 256; k++)
      moving[k] = false;
  ringMask = mask;
  if (old != mask) {
    float x, y;
    ringAxes(mask, &x, &y);
    pairedEvent(0x3010, 3, x);
    pairedEvent(0x3011, 3, y);
    old = mask;
  }
  if (pressed && (!focused || now >= releaseAt)) {
    pairedEvent(pressed, 11, 0);
    pressed = 0;
  }
  long start = requested;
  if (start != attempt) {
    attempt = start;
    pauseAt = 0;
    sentPause = false;
  }
  if (!start)
    return;
  if (!focused || onMap() || (ctx & (BIT(MAPMOVE) | BIT(MAPOK))) ||
      now - start > 1750) {
    fprintf(stderr, "JF map poll ended context=%x elapsed=%ld\n", ctx,
            now - start);
    requested = 0;
    return;
  }
  if (playing || !(ctx & BIT(FRONTOK)))
    pauseAt = 0;
  else if (!pauseAt)
    pauseAt = now;
  unsigned code = fallback(ctx, now - start, pauseAt ? now - pauseAt : 0);
  if (code == 0x300f && sentPause)
    return;
  if (code && !pressed &&
      atomic_compare_exchange_strong(&requested, &start,
                                     code == 0x300f ? start : 0)) {
    if (code == 0x300f)
      sentPause = true;
    bool ok = pairedEvent(code, 7, 1);
    fprintf(stderr, "JF map fallback button=%x sent=%d context=%x\n", code, ok,
            ctx);
    if (ok) {
      pressed = code;
      releaseAt = now + 100;
    }
  }
}
#undef GET
#undef BIT

static void contextPoll(unsigned buttons, int wheel) {
  static atomic_flag polling = ATOMIC_FLAG_INIT;
  if (atomic_flag_test_and_set(&polling))
    return;
  pollOnce(buttons, wheel);
  atomic_flag_clear(&polling);
}
