// GPL-3.0-or-later. Linux input adapter for JF PC Native Controls.
#include "pengvin_mod.h"
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern int steer(bool active, int dx, float speed);
static pengvin_host_api_t api;
static atomic_bool phone, steering, menu;
static atomic_int mx, my, click, level = 5, step = 70;
static atomic_uint previous;
static int held, turn, mapHeld;
static atomic_int pendingPin;
static double pinTime;
static double left, gap;
static void notify(const char *s) {
  api.toast(api.ctx, (pengvin_utf8_t){(const uint8_t *)s, strlen(s)}, 2500);
}
#include "hooks.h"
#include "map.h"
#include <ctype.h>
#include <math.h>
#include <pthread.h>
#include <unistd.h>
static atomic_bool armed;
static double timeout;
#include "lift.h"
static atomic_bool hot;
#include "ring_prompt.h"
static atomic_uint ringMask;
static char cue[4][24];
#include "panel.h"
#include "canvas.h"
#include "controls.h"
#include "context.h"
static bool key(uintptr_t u, uint8_t k, bool down, uint16_t repeat,
                uint8_t mods) {
  if (contextKey(k, down, repeat))
    return true;
  if ((!menu || !down) && mapKey(k, down))
    return true;
  bool panelKey = binds[PANEL][k] || ((mods & PENGVIN_MOD_CTRL) && k == 0x71);
  if (!down && binds[STEER][k])
    keySteer = steering = false;
  if (!down && binds[GRIP][k])
    keyGrip = false;
  if (!down && forwarded[k])
    return forwardAlt(k, false);
  if (!menu && forwardAlt(k, down))
    return true;
  if (!menu && binds[STEER][k]) {
    keySteer = down;
    steering = down;
    return true;
  }
  if (!menu && gymActive && binds[GRIP][k]) {
    keyGrip = down;
    grip = down;
    return true;
  }
  if (!menu && binds[GYM][k] && !(mods & PENGVIN_MOD_ALT)) {
    if (down && !repeat) {
      gymMode = (gymMode + 1) % 3;
      notify(gymMode == 1   ? "Gym on"
             : gymMode == 2 ? "Gym off"
                            : "Gym automatic");
    }
    return true;
  }
  if (!menu && gymActive && (binds[LIFT][k] || binds[PUSH][k])) {
    if (down && !repeat)
      effort = true;
    return true;
  }
  if (!menu && binds[TRACK][k]) {
    if (down && !repeat) {
      if (touch) {
        armed = !armed;
        phone = false;
        watch(false);
      } else
        phone = !phone;
      menu = steering = false;
      mx = my = click = 0;
      notify(touch ? (armed ? "Phone touch armed" : "Phone touch off")
                   : (phone ? "Directional fallback on"
                            : "Directional fallback off"));
    }
    return true;
  }
  if (!panelKey && !menu)
    return false;
  if (down && !repeat) {
    pthread_mutex_lock(&lock);
    if ((panelKey && !edit) || (k == 27 && !edit && !searching)) {
      menu = !menu;
      if (menu)
        wheelCursor(0);
      edit = searching = false;
      steering = false;
      mx = my = click = 0;
    } else
      panelkey(k);
    pthread_mutex_unlock(&lock);
  }
  return true;
}
static bool mouse(uintptr_t u, uint8_t b, int dx, int dy, int wheel) {
  contextPoll(b, wheel);
  unsigned before = atomic_exchange(&previous, b), edge = b & ~before;
  if (radioScroll(milliseconds(), wheel))
    return true;
  if (!menu && wheel) {
    unsigned w = wheel > 0 ? 129 : 130;
    if (relay[w] || binds[PANEL][w] || binds[TRACK][w] || binds[GYM][w] ||
        (gymActive && (binds[PUSH][w] || binds[LIFT][w]))) {
      key(0, w, true, 0, 0);
      key(0, w, false, 0, 0);
      return true;
    }
  }
  for (int j = 0; j < 5; j++) {
    unsigned bit = 1u << j;
    if (!(b & bit) && forwarded[124 + j])
      forwardAlt(124 + j, false);
    if (!menu && (edge & bit) && forwardAlt(124 + j, true)) {
      edge &= ~bit;
    }
    if (forwarded[124 + j])
      b &= ~bit;
    if (!menu && (edge & bit) &&
        (binds[PANEL][124 + j] || binds[TRACK][124 + j] || binds[GYM][124 + j]))
      return key(0, 124 + j, true, 0, 0);
  }
  if (menu) {
    pthread_mutex_lock(&lock);
    pointer(dx, dy, edge, wheel);
    pthread_mutex_unlock(&lock);
    return true;
  }
  if (onMap() && !phone && cursorMode && !legend) {
    steering = false;
    mx = 0;
    // Distinguish a waypoint click from a drag before sending accept.
    static int dragDistance;
    int confirm = firstBind(MAP_CONFIRM);
    if (edge & 1)
      dragDistance = 0;
    if (b & 1)
      dragDistance += abs(dx) + abs(dy);
    mapMotion(dx, dy, (b & 1) && dragDistance > 4, wheel);
    if (binds[MAP_CONFIRM][124] && confirm > 0 && confirm < 124 &&
        ((before | b) & 1)) {
      if ((before & 1) && !(b & 1) && dragDistance <= 4)
        pendingPin = confirm;
      return true;
    }
    return wheel || (b == before && (dx || dy));
  }
  if (touch && (edge & 4) && !phone)
    armed = true;
  if (phone) {
    if (edge & 2)
      click = 27;
    if (touch) {
      int k = finger(dx, dy, step, b & 1, edge & 1, wheel);
      if (k)
        click = k;
    } else {
      if (edge & 1)
        click = 13;
      else if (wheel)
        click = wheel > 0 ? 38 : 40;
      mx += dx;
      my += dy;
    }
    return true;
  }
  if (gymActive) {
    steering = false;
    mx = 0;
    unsigned tap = buttonMask(PUSH) | buttonMask(LIFT);
    liftMouse(((b & buttonMask(GRIP)) || keyGrip ? 2 : 0) | (b & tap ? 1 : 0),
              edge & tap ? 1 : 0, dy);
    return true;
  }
  steering = keySteer || (b & buttonMask(STEER));
  if (steering)
    mx += dx;
  else
    mx = 0;
  return steering;
}
static bool sendkey(int k, bool down) {
  return api.input_ext.inject_key(api.input_ext.ctx, k, down);
}
static void change(int *old, int next) {
  if (*old == next)
    return;
  if (*old && !sendkey(*old, false))
    return;
  *old = next && sendkey(next, true) ? next : 0;
}
static void reset(void) {
  wheelCursor(0);
  previousUntil = 0;
  radioStart = settingsStart = 0;
  for (int i = 0; i < 256; i++)
    previousOwned[i] = false;
  for (int i = 1; i < 256; i++)
    if (forwarded[i])
      forwardAlt(i, false);
  keyGrip = keySteer = false;
  dropGrip();
  gymActive = false;
  for (int j = 0; j < 256; j++)
    if (locationHeld[j])
      mapKey(j, false);
  pendingPin = 0;
  change(&mapHeld, 0);
  linger = 0;
  change(&turn, 0);
  change(&held, 0);
  steering = phone = menu = false;
  previous = mx = my = click = 0;
  armed = false;
  watch(false);
  timeout = 0;
  gap = left = 0;
  steer(false, 0, 0.5f);
}
static void tick(uintptr_t u, uint32_t frame, double dt, bool ready) {
  if (!api.input.window_focused()) {
    reset();
    return;
  }
  if (touch) {
    bool seeing = watch(armed);
    if (seeing)
      timeout = 0;
    else if (armed && (timeout += dt) > (phone ? 0.12 : 4.0)) {
      armed = false;
      timeout = 0;
    }
    if (phone != seeing) {
      click = mx = my = 0;
      phone = seeing;
      if (phone)
        wheelCursor(0);
    }
    if (phone && !menu) {
      int keycode = finger(0, 0, step, previous & 1, false, 0);
      if (keycode)
        click = keycode;
    }
  }
  if (mapHeld && ((pinTime -= dt) <= 0 || !onMap()))
    change(&mapHeld, 0);
  int pin = atomic_exchange(&pendingPin, 0);
  if (pin && onMap() && !menu) {
    change(&mapHeld, pin);
    pinTime = .06;
  }
  liftTick(dt);
  long now = milliseconds();
  if (now < previousUntil && radioActive(now))
    controlId(0xb8cf12de, 1.f);
  int axis = radioAxis;
  if (axis && !menu && !phone)
    controlId(axis > 0 ? 0x69cf4b1f : 0x7e8db55c, 1.f);
  if (hot && !menu && !phone && ringMask) {
    float x, y;
    ringAxes(ringMask, &x, &y);
    controlId(0xf742c141, x);
    controlId(0xd155cccb, y);
  }
  bool nav = phone && !menu;
  int dir =
      steer(!nav && steering, nav ? 0 : atomic_exchange(&mx, 0), level * 0.1f);
  change(&turn, dir < 0   ? firstBind(LEFTKEY)
                : dir > 0 ? firstBind(RIGHTKEY)
                          : 0);
  if (!nav) {
    change(&held, 0);
    left = gap = 0;
    return;
  }
  if (held) {
    left -= dt;
    if (left <= 0) {
      change(&held, 0);
      gap = 0.05;
    }
    return;
  }
  if ((gap -= dt) > 0)
    return;
  int k = atomic_exchange(&click, 0);
  int x = mx, y = my;
  if (!k && (abs(x) >= step || abs(y) >= step)) {
    k = abs(x) > abs(y) ? (x < 0 ? 37 : 39) : (y < 0 ? 38 : 40);
    mx = my = 0;
  }
  if (k) {
    change(&held, k);
    left = 0.05;
  }
}
static void stop(uintptr_t u) {
  reset();
  detach();
}
bool pengvin_mod_entry(const pengvin_host_api_t *host,
                       pengvin_mod_callbacks_t *cb) {
  if (!host || !cb || host->abi_version != 1 || host->size < sizeof api ||
      !host->input_ext.inject_key || !host->input.window_focused ||
      !host->toast)
    return false;
  api = *host;
  loadprofile();
  snapshot();
  for (int i = 0; i < 4; i++)
    snprintf(cue[i], 24, "%s",
             primary[dirs[i]] ? label(primary[dirs[i]]) : "-");
  touch = install_phone();
  if (!install_map() && api.title_base)
    fprintf(stderr, "JF map mouse unavailable on this build\n");
  if (api.title_base && !installRingPrompt())
    fprintf(stderr,
            "JF stock ring prompt suppression unavailable on this build\n");
  *cb = (pengvin_mod_callbacks_t){.size = sizeof *cb,
                                  .overlay = overlay,
                                  .on_key = key,
                                  .on_mouse = mouse,
                                  .tick = tick,
                                  .shutdown = stop};
  return true;
}
