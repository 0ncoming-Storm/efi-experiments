// video.h

// ====================================================
// #include "uefi.h"
// ====================================================
#ifndef VIDEO_H
#define VIDEO_H
#include "uefi.h"

extern uint32_t *pixel_buffer;
extern uint32_t *back_buffer;
extern uint32_t screen_width;
extern uint32_t screen_height;

typedef struct {
  int32_t x0, y0, x1, y1;
} vector_line_t;
typedef struct {
  int32_t x, y, r;
} vector_circle_t;
typedef struct {
  uint32_t width;
  uint32_t height;
  uint32_t *data;
} efi_bitmap_t;

uint32_t *init_display(void);
void fast_buffer_flip(void);
void set_canvas_color(uint32_t color);
void draw_pixel(int32_t x, int32_t y, uint32_t color);
void draw_pixel_blend(int32_t x, int32_t y, uint32_t color, uint8_t alpha);
void draw_line(vector_line_t *line, uint32_t color);
void draw_circle(vector_circle_t *circ, uint32_t color);
void draw_bitmap(uint32_t start_x, uint32_t start_y, efi_bitmap_t *bmp);
#endif
