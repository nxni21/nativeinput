// JF mouselook.rs map handler, adapted to PengVIn's Win64 entry bridge.
// Only use the camera during its own update. Never keep a widget across frames.
#include <math.h>
#include <stdatomic.h>
#include <time.h>
static atomic_long mapSeen;
static atomic_bool cursorMode = true, followCursor, hostGym, hostMap, legend;
static _Thread_local _Alignas(16) float pos[4];
// JF map_center_cursor_before. Only override the game's recenter call.
static void __attribute__((ms_abi)) centerMap(uintptr_t *regs) {
  if (regs[17] == api.title_base + 0x2323397 && cursorMode && followCursor &&
      !legend && pos[0] > 0)
    regs[1] = (uintptr_t)pos;
}
static atomic_int mapDX, mapDY, panX, panY, zoomSteps, screenW = 1920,
                                                       screenH = 1080;
static long milliseconds(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
static bool onMap(void) {
  long last = mapSeen;
  return last && milliseconds() - last < 180;
}
static void mapMotion(int dx, int dy, bool drag, int wheel) {
  mapDX += dx;
  mapDY += dy;
  if (drag) {
    panX += dx;
    panY += dy;
  }
  if (wheel)
    zoomSteps += wheel > 0 ? 1 : -1;
}
#define READMAP(a, v) read_title((a), (uint8_t *)&(v), sizeof(v))
#define GAME(off, ret, ...)                                                    \
  ((ret(__attribute__((ms_abi)) *)(__VA_ARGS__))(base + (off)))
static void __attribute__((ms_abi)) mapUpdate(uintptr_t *regs) {
  uintptr_t h = regs[0], base = api.title_base, vt, bound, holder, c, view;
  uint8_t enabled, v1, v2, active, inside;
  uint32_t flags, opening;
  if (!h || !READMAP(h, vt) || vt != base + 0x61bae50 ||
      !READMAP(h + 0x3c, enabled) || !enabled || !READMAP(h + 0x48, bound) ||
      !bound || !READMAP(h + 0x30, holder) || !holder ||
      !READMAP(holder + 16, c) || !c || (c & 15) ||
      !READMAP(c + 0x148, flags) || (flags & 0x400) ||
      !READMAP(c + 0x153, v1) || v1 != 1 || !READMAP(c + 0x155, v2) ||
      v2 != 1 || !READMAP(c + 0x1c0, view) || !view ||
      !READMAP(c + 0x450, opening) || opening || !READMAP(h + 0x159, active))
    return;

  if (!onMap()) {
    pos[0] = pos[1] = .5f;
    followCursor = false;
    mapDX = mapDY = panX = panY = zoomSteps = 0;
  }
  mapSeen = milliseconds();
  int x = atomic_exchange(&mapDX, 0), y = atomic_exchange(&mapDY, 0),
      dx = atomic_exchange(&panX, 0), dy = atomic_exchange(&panY, 0),
      wheel = atomic_exchange(&zoomSteps, 0);
  if (!cursorMode || legend)
    return;
  if (x || y || wheel)
    followCursor = true;
  if (!followCursor)
    return;
  pos[0] = fminf(.997f, fmaxf(.003f, pos[0] + (float)x / screenW));
  pos[1] = fminf(.997f, fmaxf(.003f, pos[1] + (float)y / screenH));
  if (!active)
    GAME(0x2324060, void, uintptr_t)(h);
  GAME(0x23246d0, void, uintptr_t, float *)(h, pos);
  GAME(0x23240c0, void, uintptr_t, uint8_t)(h, 1);
  if (dx || dy) {
    float heading, z;
    if (!READMAP(c + 0x238, heading) || !READMAP(c + 0x314, z) ||
        !isfinite(heading) || !isfinite(z) || z <= .05f)
      return;
    float a = heading * .017453293f, k = 2.5f / z;
    _Alignas(16) float delta[4] = {(-dx * cosf(a) + dy * sinf(a)) * k,
                                   (dy * cosf(a) + dx * sinf(a)) * k, 0, 0};
    GAME(0x22daac0, uint8_t, uintptr_t, float *)(c, delta);
  }
  if (wheel && READMAP(c + 0x3cc, inside) && !inside)
    GAME(0x22daf20, uint8_t, uintptr_t, float,
         float *)(c, powf(1.24f, fminf(12, fmaxf(-12, wheel))), pos);
  if (dx || dy || wheel) {
    GAME(0x22c9be0, void, uintptr_t)(c);
    GAME(0x2324120, void, uintptr_t, uint8_t)(h, 1);
  }
}
static bool install_map(void) {
  if (!api.title_base || api.title_image_size < 0x61bae58 || !api.memory.read ||
      !api.detours.install || !api.detours.remove)
    return false;
  static const struct {
    int off, n;
    uint8_t sig[12];
  } checks[] = {
      {0x2322ea0, 8, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54}},
      {0x2324060, 8, {0x56, 0x57, 0x48, 0x83, 0xec, 0x48, 0x48, 0x89}},
      {0x23246d0, 8, {0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x50, 0xc5}},
      {0x23240c0, 8, {0x48, 0x81, 0xc1, 0x59, 1, 0, 0, 0x45}},
      {0x22daac0, 5, {0x56, 0x48, 0x83, 0xec, 0x60}},
      {0x22daf20,
       12,
       {0x48, 0x83, 0xec, 0x28, 0x48, 0x83, 0xb9, 0xc0, 1, 0, 0, 0}},
      {0x22c9be0, 8, {0x56, 0x48, 0x83, 0xec, 0x40, 0xc4, 0xe2, 0x79}},
      {0x2324120, 8, {0x38, 0x91, 0x5b, 1, 0, 0, 0x75, 1}}};
  for (unsigned i = 0; i < sizeof checks / sizeof *checks; i++) {
    uint8_t bytes[12];
    if (!read_title(api.title_base + checks[i].off, bytes, checks[i].n) ||
        memcmp(bytes, checks[i].sig, checks[i].n))
      return false;
  }
  uint8_t call[5];
  int32_t rel;
  if (!read_title(api.title_base + 0x2323392, call, 5) || call[0] != 0xe8)
    return false;
  memcpy(&rel, call + 1, 4);
  if (0x2323397 + rel != 0x23246d0)
    return false;
  if (!attach(7, api.title_base + checks[0].off, checks[0].sig, 8,
              (uintptr_t)mapUpdate))
    return false;
  if (!attach(8, api.title_base + 0x23246d0, checks[2].sig, 8,
              (uintptr_t)centerMap))
    fprintf(stderr,
            "JF optional cursor recenter unavailable, map camera active\n");
  return true;
}
#undef GAME
#undef READMAP
