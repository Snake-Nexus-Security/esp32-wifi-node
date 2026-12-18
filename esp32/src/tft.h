#pragma once

void tft_init(void);
void tft_fill(unsigned short color);

void tft_rect(int x, int y, int w, int h, unsigned short color);
void tft_text(int x, int y, const char *text,
              unsigned short color, int scale);
