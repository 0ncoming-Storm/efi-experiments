#include "video.h"
#include "math_utils.h"
#include "uefi.h"

uint32_t *pixel_buffer;
uint32_t *back_buffer;
uint32_t screen_width;
uint32_t screen_height;
uint32_t screen_stride;

uint32_t *init_display() {
  efi_guid_t gop_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
  efi_gop_t *gop = NULL;
  efi_status_t status = BS->LocateProtocol(&gop_guid, NULL, (void **)&gop);

  gop->SetMode(gop, 4);

  if (status != EFI_SUCCESS || !gop) {
    printf("Error: Could not locate Graphics Output Protocol!\n");
    while (1)
      __asm__ __volatile__("hlt");
  }

  screen_stride = gop->Mode->Information->PixelsPerScanLine;
  screen_width = gop->Mode->Information->HorizontalResolution;
  screen_height = gop->Mode->Information->VerticalResolution;

  uintn_t buffer_size = screen_height * screen_stride * sizeof(uint32_t);
  back_buffer = (uint32_t *)malloc(buffer_size);
  pixel_buffer = (uint32_t *)gop->Mode->FrameBufferBase;

  return pixel_buffer;
}

void fast_buffer_flip() {
  uintn_t total_bytes = screen_height * screen_stride * sizeof(uint32_t);
  uintn_t qwords = total_bytes / 8;
  uint32_t *dst = pixel_buffer;
  uint32_t *src = back_buffer;

  __asm__ __volatile__("rep movsq\n\t"
                       : "+D"(dst), "+S"(src), "+c"(qwords)
                       :
                       : "memory");
}

void set_canvas_color(uint32_t color) {
  // Optimized for faster memory filling sequentially
  uint32_t total_pixels = screen_height * screen_stride;
  for (uint32_t i = 0; i < total_pixels; i++) {
    back_buffer[i] = color;
  }
}

void draw_pixel(int32_t x, int32_t y, uint32_t color) {
  if (x >= 0 && x < (int32_t)screen_width && y >= 0 &&
      y < (int32_t)screen_height) {
    back_buffer[(y * screen_stride) + x] = color;
  }
}

// Internal blending function that safely samples from the RAM back_buffer
void draw_pixel_blend(int32_t x, int32_t y, uint32_t color, uint8_t alpha) {
  if (x < 0 || x >= (int32_t)screen_width || y < 0 ||
      y >= (int32_t)screen_height)
    return;

  if (alpha == 0)
    return;

  uint32_t offset = (y * screen_stride) + x;
  if (alpha == 255) {
    back_buffer[offset] = color;
    return;
  }

  uint32_t bg = back_buffer[offset];

  // UEFI standard BGRA format extraction
  uint32_t b_bg = bg & 0xFF;
  uint32_t b_fg = color & 0xFF;
  uint32_t g_bg = (bg >> 8) & 0xFF;
  uint32_t g_fg = (color >> 8) & 0xFF;
  uint32_t r_bg = (bg >> 16) & 0xFF;
  uint32_t r_fg = (color >> 16) & 0xFF;

  // Faster integer-only blending: (fg * alpha + bg * (255 - alpha)) / 255
  uint32_t b_out = ((b_fg * alpha) + (b_bg * (255 - alpha))) / 255;
  uint32_t g_out = ((g_fg * alpha) + (g_bg * (255 - alpha))) / 255;
  uint32_t r_out = ((r_fg * alpha) + (r_bg * (255 - alpha))) / 255;

  back_buffer[offset] = b_out | (g_out << 8) | (r_out << 16);
}

void draw_bitmap(uint32_t start_x, uint32_t start_y, efi_bitmap_t *bmp) {
  for (uint32_t y = 0; y < bmp->height; y++) {
    for (uint32_t x = 0; x < bmp->width; x++) {
      uint32_t pixel_index_id = bmp->data[(y * bmp->width) + x];
      if (pixel_index_id != 0) {
        uint32_t color = (pixel_index_id == 2) ? 0x00FF0000 : 0x00000000;
        draw_pixel(start_x + x, start_y + y, color);
      }
    }
  }
}

// ====================================================
// SHAPE DRAWING (SMOOTH LINES & CIRCLES)
// ====================================================

// High-speed, float-free smooth line drawing (Xiaolin Wu Fixed-Point)
void draw_line(vector_line_t *line, uint32_t color) {
  int32_t x0 = line->x0, y0 = line->y0, x1 = line->x1, y1 = line->y1;
  int steep = manual_abs(y1 - y0) > manual_abs(x1 - x0);

  if (steep) { //line steepness > 45 grad
    int32_t tmp = x0;
    x0 = y0;
    y0 = tmp;
    tmp = x1;
    x1 = y1;
    y1 = tmp;
  }
  if (x0 > x1) {
    int32_t tmp = x0;
    x0 = x1;
    x1 = tmp;
    tmp = y0;
    y0 = y1;
    y1 = tmp;
  }

  int32_t dx = x1 - x0;
  int32_t dy = y1 - y0;

  // Handle vertical/horizontal fallback limits cleanly
  if (dx == 0) {
    if (steep) {
      for (int32_t x = x0; x <= x1; x++)
        draw_pixel(y0, x, color);
    } else {
      for (int32_t x = x0; x <= x1; x++)
        draw_pixel(x, y0, color);
    }
    return;
  }

  // Use 16.16 fixed-point math instead of float variables
  int32_t gradient = (dy << 16) / dx;
  int32_t intery = y0 << 16;

  if (steep) {
    for (int32_t x = x0; x <= x1; x++) {
      uint8_t alpha2 = (intery >> 8) & 0xFF; // Fractional part
      uint8_t alpha1 = 255 - alpha2;

      draw_pixel_blend(intery >> 16, x, color, alpha1);
      draw_pixel_blend((intery >> 16) + 1, x, color, alpha2);
      intery += gradient;
    }
  } else {
    for (int32_t x = x0; x <= x1; x++) {
      uint8_t alpha2 = (intery >> 8) & 0xFF;
      uint8_t alpha1 = 255 - alpha2;

      draw_pixel_blend(x, intery >> 16, color, alpha1);
      draw_pixel_blend(x, (intery >> 16) + 1, color, alpha2);
      intery += gradient;
    }
  }
}

void draw_circle(vector_circle_t *circ, uint32_t color) {
  int32_t x = 0;
  int32_t y = circ->r;
  int32_t d = 3 - 2 * circ->r;

  while (y >= x) {
    draw_pixel(circ->x + x, circ->y + y, color);
    draw_pixel(circ->x - x, circ->y + y, color);
    draw_pixel(circ->x + x, circ->y - y, color);
    draw_pixel(circ->x - x, circ->y - y, color);
    draw_pixel(circ->x + y, circ->y + x, color);
    draw_pixel(circ->x - y, circ->y + x, color);
    draw_pixel(circ->x + y, circ->y - x, color);
    draw_pixel(circ->x - y, circ->y - x, color);

    x++;
    if (d > 0) {
      y--;
      d = d + 4 * (x - y) + 10;
    } else {
      d = d + 4 * x + 6;
    }
  }
}
