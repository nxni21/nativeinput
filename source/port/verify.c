#include "pengvin_mod.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static pengvin_host_api_t api;
#include "hooks.h"
#include "map.h"
static bool hot;
#include "ring_prompt.h"
static bool readmem(uintptr_t a, uint8_t *p, size_t n) {
  memcpy(p, (void *)a, n);
  return true;
}
static int __attribute__((ms_abi)) original(int a, int b, int c, int d, int e) {
  return a + b + c + d + e;
}
static uint32_t check(uintptr_t ctx, const pengvin_detour_desc_t *d,
                      uint64_t *h) {
  assert(!memcmp((void *)d->target, d->expected, d->expected_len));
  *d->out_original = (uintptr_t)original;
  return 0;
}
static uint32_t remove_hook(uintptr_t c, uint64_t h) { return 0; }
int main(int argc, char **argv) {
  FILE *f = fopen(argv[1], "rb");
  assert(f);
  unsigned char *base = calloc(1, 0x7000000);
  fseek(f, 0x400, SEEK_SET);
  assert(fread(base + 4096, 1, 0x5f3f966, f) == 0x5f3f966);
  api.title_base = (uintptr_t)base;
  api.title_image_size = 0x7000000;
  api.memory.read = readmem;
  api.detours.install = check;
  api.detours.remove = remove_hook;
  assert(!memcmp(
      base + 0x41c94d0,
      "\x56\x57\x53\x48\x83\xec\x20\x48\x8d\x71\x08\x48\x89\xcb\x48\x89", 16));
  puts("Pad subscriber signature OK");
  touch = install_phone();
  assert(touch && installed == 7);
  assert(install_map() && installed == 9);
  puts("Map signatures OK");
  assert(installRingPrompt() && installed == 10);
  puts("Ring prompt signatures OK");
  typedef int(__attribute__((ms_abi)) * call)(int, int, int, int, int);
  call fwd = (call)(uintptr_t)entry3;
  assert(fwd(1, 2, 3, 4, 5) == 15);
  puts("Phone signatures and Win64 forwarding OK");
  detach();
}
