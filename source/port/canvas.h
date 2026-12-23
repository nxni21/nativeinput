#include <cairo.h>
static _Thread_local cairo_t *c;
static void jfFont(float scale) {
  cairo_matrix_t m;
  cairo_matrix_init_scale(&m, 15.5 * scale, 19 * scale);
  cairo_set_font_matrix(c, &m);
}
static void jfText(uintptr_t u, float x, float y, pengvin_utf8_t s, float f,
                   float r, float g, float b, float a, int32_t align) {
  cairo_set_source_rgba(c, r, g, b, a);
  jfFont(f);
  cairo_move_to(c, roundf(x), roundf(y + 16 * f));
  cairo_show_text(c, (const char *)s.data);
}
static void jfRect(uintptr_t u, float x, float y, float w, float h, float r,
                   float g, float b, float a, float rad) {
  cairo_set_source_rgba(c, r, g, b, a);
  if (rad <= 0) {
    cairo_rectangle(c, roundf(x), roundf(y), roundf(x + w) - roundf(x),
                    roundf(y + h) - roundf(y));
    cairo_fill(c);
    return;
  }
  double t = M_PI / 2;
  cairo_new_sub_path(c);
  cairo_arc(c, x + w - rad, y + rad, rad, -t, 0);
  cairo_arc(c, x + w - rad, y + h - rad, rad, 0, t);
  cairo_arc(c, x + rad, y + h - rad, rad, t, 2 * t);
  cairo_arc(c, x + rad, y + rad, rad, 2 * t, 3 * t);
  cairo_close_path(c);
  cairo_fill(c);
}
static void jfMeasure(uintptr_t u, pengvin_utf8_t t, float scale, float *w,
                      float *h) {
  jfFont(scale);
  cairo_text_extents_t a;
  cairo_text_extents(c, (const char *)t.data, &a);
  *w = a.x_advance;
  *h = 19 * scale;
}
static void jfClip(uintptr_t u, float x, float y, float w, float h) {
  cairo_save(c);
  cairo_rectangle(c, x, y, w, h);
  cairo_clip(c);
}
static void jfUnclip(uintptr_t u) { cairo_restore(c); }

// Keep font metrics consistent across all F2 sizes. Native HUD is the fallback.
static void overlay(uintptr_t u, Surface *o) {
  static uint32_t tiles[4];
  static int prevW, prevH;
  static cairo_surface_t *surface;
  static atomic_flag rendering = ATOMIC_FLAG_INIT;
  if (!o || !menu || !o->canvas_create || !o->canvas_update ||
      !o->canvas_draw || !o->canvas_destroy || o->width < 1 || o->height < 1 ||
      o->width > 4096 || o->height > 4096) {
    drawPanel(u, o);
    return;
  }
  if (atomic_flag_test_and_set(&rendering))
    return;
  // PengVIn limits individual canvases to 2048 pixels per side.
  int W = lroundf(o->width), H = lroundf(o->height);
  if (W != prevW || H != prevH) {
    for (int i = 0; i < 4; i++)
      if (tiles[i]) {
        o->canvas_destroy(o->ctx, tiles[i]);
        tiles[i] = 0;
      }
    if (surface)
      cairo_surface_destroy(surface);
    surface = NULL;
    prevW = W;
    prevH = H;
  }
  if (!surface)
    surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, W, H);
  bool ok = false;
  if (cairo_surface_status(surface) == CAIRO_STATUS_SUCCESS) {
    c = cairo_create(surface);
    cairo_font_options_t *opts = cairo_font_options_create();
    cairo_font_options_set_hint_style(opts, CAIRO_HINT_STYLE_FULL);
    cairo_font_options_set_antialias(opts, CAIRO_ANTIALIAS_GRAY);
    cairo_set_font_options(c, opts);
    cairo_font_options_destroy(opts);
    cairo_set_operator(c, CAIRO_OPERATOR_CLEAR);
    cairo_paint(c);
    cairo_set_operator(c, CAIRO_OPERATOR_OVER);
    cairo_select_font_face(c, "DejaVu Sans Condensed", 0,
                           CAIRO_FONT_WEIGHT_BOLD);
    Surface target = {.width = W,
                      .height = H,
                      .text = jfText,
                      .measure = jfMeasure,
                      .rect = jfRect,
                      .push_clip = jfClip,
                      .pop_clip = jfUnclip};
    drawPanel(0, &target);
    screenW = o->width;
    screenH = o->height;
    cairo_destroy(c);
    c = NULL;
    cairo_surface_flush(surface);
    unsigned char *rgba = cairo_image_surface_get_data(surface);
    for (size_t j = 0; j < W * H * 4; j += 4) {
      unsigned a = rgba[j + 3];
      if (!a)
        continue;
      unsigned blue = rgba[j], red = rgba[j + 2];
      if (a == 255) {
        rgba[j] = red;
        rgba[j + 2] = blue;
      } else {
        rgba[j] = red * 255 / a;
        rgba[j + 1] = rgba[j + 1] * 255 / a;
        rgba[j + 2] = blue * 255 / a;
      }
    }
    ok = true;
    for (int pass = 0; pass < 2 && ok; pass++) {
      int i = 0;
      for (int y = 0; y < H && ok; y += 2048)
        for (int x = 0; x < W && ok; x += 2048, i++) {
          int w = W - x > 2048 ? 2048 : W - x, h = H - y > 2048 ? 2048 : H - y;
          if (!tiles[i])
            tiles[i] = o->canvas_create(o->ctx, w, h);
          size_t start = 4u * (y * W + x);
          ok = tiles[i] &&
               (pass ? o->canvas_draw(o->ctx, tiles[i], x, y, w, h, 1, 1, 1, 1)
                     : o->canvas_update(o->ctx, tiles[i], rgba + start,
                                        4u * ((h - 1) * W + w), W * 4));
        }
    }
  }
  atomic_flag_clear(&rendering);
  if (!ok)
    drawPanel(u, o);
}
