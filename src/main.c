#include "math_utils.h"
#include "uefi.h"
#include "video.h"

// ====================================================
// GLOBAL VARIABLES & ENGINE STATES
// ====================================================

int _fltused = 1;

int32_t cursor_x = 0;
int32_t cursor_y = 0;
#define CURSOR_CENTER_OFFSET 4

// ====================================================
// MAIN ENTRY
// ====================================================

int main(int argc, char **argv) {
  (void)argc;
  (void)argv;
  gBS->SetWatchdogTimer(0, 0, 0, NULL);

  efi_time_t now;
  if (RT->GetTime(&now, NULL) == EFI_SUCCESS)
    srand(now.Nanosecond);
  ST->ConOut->ClearScreen(ST->ConOut);

  // 1. Initialize display variables and start with a clean frame
  init_display();
  set_canvas_color(0x00000000); // Start with a solid black screen background
  fast_buffer_flip();

  while (1) {
    // Clear the canvas to a dark background so shapes are highly visible
    set_canvas_color(((rand() & 0xFF) << 16) | ((rand() & 0xFF) << 8) |
                     (rand() & 0xFF));

    // ---- DRAW RANDOM SMOOTH LINES ----
    for (int i = 0; i < 15; i++) {
      vector_line_t random_line;
      random_line.x0 = rand() % screen_width;
      random_line.y0 = rand() % screen_height;
      random_line.x1 = rand() % screen_width;
      random_line.y1 = rand() % screen_height;

      uint32_t line_color =
          ((rand() & 0xFF) << 16) | ((rand() & 0xFF) << 8) | (rand() & 0xFF);
      draw_line(&random_line, line_color);
    }

    // ---- DRAW RANDOM SMOOTH CIRCLES ----
    for (int i = 0; i < 10; i++) {
      vector_circle_t random_circ;
      random_circ.x = rand() % screen_width;
      random_circ.y = rand() % screen_height;

      // Keep radius safe relative to screen real estate (between 10 and 150
      // pixels)
      random_circ.r = 10 + (rand() % 140);

      uint32_t circ_color =
          ((rand() & 0xFF) << 16) | ((rand() & 0xFF) << 8) | (rand() & 0xFF);
      draw_circle(&random_circ, circ_color);
    }

    // Push the entire composited frame from RAM backbuffer to screen VRAM at
    // once
    fast_buffer_flip();

    // 10,000,000 microseconds = exactly 10 seconds stall delay
    BS->Stall(10000000);
  }
}
