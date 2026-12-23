extern bool setup_phone(uintptr_t), watch(bool);
extern int finger(int, int, int, bool, bool, int);
extern void entry0(void), entry1(void), entry2(void), entry3(void),
    entry4(void), entry5(void), entry6(void), entry7(void), entry8(void);
uintptr_t originals[9], callbacks[9];
static uint64_t handles[10];
static int installed;
static bool touch;
bool read_title(uint64_t a, uint8_t *p, size_t n) {
  return api.memory.read(a, p, n);
}
bool attach(size_t i, uintptr_t at, const uint8_t *sig, size_t n,
            uintptr_t fn) {
  void (*entries[])(void) = {entry0, entry1, entry2, entry3, entry4,
                             entry5, entry6, entry7, entry8};
  callbacks[i] = fn;
  pengvin_detour_desc_t d = {sizeof d,     0, at, sig, n, (uintptr_t)entries[i],
                             &originals[i]};
  unsigned err = api.detours.install(api.detours.ctx, &d, &handles[installed]);
  if (err) {
    fprintf(stderr, "JF input hook %zu failed (%u)\n", i, err);
    return false;
  }
  installed++;
  return true;
}
static void detach(void) {
  watch(false);
  while (installed)
    api.detours.remove(api.detours.ctx, handles[--installed]);
}
// Keep detour handles in installation order.
static bool install_phone(void) {
  if (!api.title_base || api.title_image_size < 0x6320000 || !api.memory.read ||
      !api.detours.install || !api.detours.remove)
    return false;
  if (setup_phone(api.title_base))
    return true;
  detach();
  return false;
}
