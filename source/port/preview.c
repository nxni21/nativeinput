#include "input.c"
int main() {
  cairo_surface_t *s =
      cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 2560, 1440);
  c = cairo_create(s);
  cairo_select_font_face(c, "DejaVu Sans Condensed", 0, CAIRO_FONT_WEIGHT_BOLD);
  loadprofile();
  touch = true;
  menu = true;
  for (int i = 1; i <= count; i++)
    if (!strcmp(names[i], "Radio / Previous option (vehicle)"))
      jump(i);
  strcpy(query, "Radio /");
  filter();
  offset = 0;
  px = 590;
  py = 705;
  Surface o = {.width = 2560,
               .height = 1440,
               .text = jfText,
               .measure = jfMeasure,
               .push_clip = jfClip,
               .pop_clip = jfUnclip,
               .rect = jfRect};
  overlay(0, &o);
  cairo_surface_write_to_png(s, "/tmp/jf-preview.png");
}
