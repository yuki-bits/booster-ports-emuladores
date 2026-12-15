#pragma once

void intro_show(const char *png_path, int width, int height);

unsigned char *yuki_png_load_rgba(const char *path, int *out_w, int *out_h);
