#pragma once

int video_init(int width, int height, int headless);
void video_swap(void);

int video_poll_quit(void);
void video_clear_black(void);
void video_shutdown(void);
int video_is_headless(void);

int video_set_vsync(int on);

void *video_gl_proc(const char *name);

int video_screenshot(const char *path);
