#include "pengvin_mod.h"
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
static bool held[256], focused = true;
static bool focus(void) { return focused; }
static bool inject(uintptr_t ctx, uint8_t k, bool down) {
  held[k] = down;
  return true;
}
static void toast(uintptr_t c, pengvin_utf8_t t, uint32_t ms) {}
int main(int argc, char **argv) {
  void *so = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  assert(so);
  pengvin_mod_entry_fn start = dlsym(so, "pengvin_mod_entry");
  assert(start);
  pengvin_host_api_t h = {.size = sizeof h,
                          .toast = toast,
                          .input.window_focused = focus,
                          .input_ext.inject_key = inject};
  pengvin_mod_callbacks_t cb = {0};
  assert(!start(&h, &cb));
  h.abi_version = 1;
  assert(start(&h, &cb));
  assert(!cb.on_mouse(0, 0, 100, 0, 0));
  assert(cb.on_key(0, 0x71, true, 0, 0));
  assert(cb.on_key(0, 39, true, 0, 0));
  assert(cb.on_key(0, 0x71, true, 0, 0));
  assert(cb.on_key(0, 0x72, true, 0, 0));
  assert(cb.on_mouse(0, 0, 80, 0, 0));
  cb.tick(0, 1, .016, true);
  assert(held[39]);
  cb.tick(0, 2, .06, true);
  assert(!held[39]);
  cb.on_mouse(0, 1, 0, 0, 0);
  cb.tick(0, 3, .06, true);
  assert(held[13]);
  focused = false;
  cb.tick(0, 4, .01, true);
  assert(!held[13]);
  focused = true;
  assert(cb.on_mouse(0, 8, 0, 0, 0));
  cb.tick(0, 5, .016, true);
  cb.on_mouse(0, 8, -300, 0, 0);
  cb.tick(0, 6, .016, true);
  assert(held['A']);
  cb.shutdown(0);
  assert(!held['A']);
  dlclose(so);
  puts("ABI and input tests passed");
}
