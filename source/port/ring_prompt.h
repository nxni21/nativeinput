// RICO's live icon requests are made every frame by RicoLive.tick.
// Keep its wrapper alive so the stock picture returns when hotwiring ends.
// Only the child class changes. Never edit the game's strings or icon files.
static bool ringPicture(const char *s, size_t n) {
  static const char suffix[] = "input_icons::Main_Button_";
  const size_t m = sizeof suffix - 1;
  if (n < 5 + m + 4 || memcmp(s, "rico:", 5))
    return false;
  const char *name = s + n - 4 - m;
  if ((name != s + 5 && name[-1] != '.') || memcmp(name, suffix, m))
    return false;
  unsigned id = 0;
  for (size_t i = n - 4; i < n; i++) {
    if (s[i] < '0' || s[i] > '9')
      return false;
    id = id * 10 + s[i] - '0';
  }
  // LIVE_BASE + left stick pictures or KEY_CAP_BASE + W.
  return (id >= 1012 && id <= 1015) || (id >= 1017 && id <= 1020) ||
         id == 1058 || id == 1144;
}
typedef uintptr_t(__attribute__((ms_abi)) * Definition)(uintptr_t, uintptr_t,
                                                        uintptr_t, uintptr_t,
                                                        uintptr_t, uintptr_t);
static uintptr_t originalDefinition;
typedef struct {
  uint32_t type;
  uint32_t reserved[3];
  uintptr_t node;
} IconValue;
typedef struct {
  uintptr_t text;
  uint64_t reserved[2];
  uint32_t refs, flags, length, padding;
} IconString;
static uintptr_t __attribute__((ms_abi))
ringDefinition(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d, uintptr_t e,
               uintptr_t arg) {
  Definition next = (Definition)originalDefinition;
  if (hot && arg) {
    IconValue value;
    IconString node;
    char name[256];
    if (read_title(arg, (uint8_t *)&value, sizeof value) && value.node &&
        read_title(value.node, (uint8_t *)&node, sizeof node) && node.text &&
        node.length >= 30 && node.length < sizeof name &&
        read_title(node.text, (uint8_t *)name, node.length) &&
        ringPicture(name, node.length)) {
      // This build's getDefinition borrows the text synchronously and adds
      // and drops one temporary node reference. Supply a private string view.
      static const char empty[] = "flash.display.Sprite";
      node.text = (uintptr_t)empty;
      node.length = sizeof empty - 1;
      node.refs = 1;
      value.node = (uintptr_t)&node;
      return next(a, b, c, d, e, (uintptr_t)&value);
    }
  }
  return next(a, b, c, d, e, arg);
}
static bool installRingPrompt(void) {
  static const uint8_t head[] = {0x56, 0x48, 0x83, 0xec, 0x30, 0x48, 0x8b,
                                 0x4c, 0x24, 0x68, 0x4c, 0x89, 0xc8, 0x44,
                                 0x8b, 0x09, 0x48, 0x8b, 0x71, 0x10};
  static const uint8_t lookup[] = {
      0x44, 0x8b, 0x46, 0x20, 0x4c, 0x8b, 0x0e, 0x48, 0x8b, 0x89,
      0x98, 0,    0,    0,    0x44, 0x89, 0x44, 0x24, 0x20, 0x49,
      0x89, 0xc0, 0xe8, 0x39, 0,    0,    0,    0xff, 0x4e, 0x18};
  uint8_t bytes[sizeof lookup];
  uintptr_t target = api.title_base + 0x58f2af0;
  if (!api.title_base || api.title_image_size < 0x58f2b90 || !api.memory.read ||
      !api.detours.install || !api.detours.remove ||
      !read_title(target, bytes, sizeof head) ||
      memcmp(bytes, head, sizeof head) ||
      !read_title(target + 0x4c, bytes, sizeof lookup) ||
      memcmp(bytes, lookup, sizeof lookup))
    return false;
  pengvin_detour_desc_t desc = {sizeof desc,
                                0,
                                target,
                                head,
                                sizeof head,
                                (uintptr_t)ringDefinition,
                                &originalDefinition};
  unsigned err =
      api.detours.install(api.detours.ctx, &desc, &handles[installed]);
  if (err)
    return false;
  installed++;
  return true;
}
