#define _GNU_SOURCE
#include "video.h"
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
extern int g_vid_w, g_vid_h;

#define SDL_INIT_VIDEO                0x00000020u
#define SDL_INIT_GAMECONTROLLER       0x00002000u
#define SDL_WINDOW_OPENGL             0x00000002u
#define SDL_WINDOW_FULLSCREEN_DESKTOP 0x00001001u
#define SDL_WINDOWPOS_CENTERED        0x2FFF0000
#define SDL_GL_RED_SIZE               0
#define SDL_GL_GREEN_SIZE             1
#define SDL_GL_BLUE_SIZE              2
#define SDL_GL_ALPHA_SIZE             3
#define SDL_GL_DOUBLEBUFFER           5
#define SDL_GL_DEPTH_SIZE             6
#define SDL_GL_STENCIL_SIZE           7
#define SDL_GL_CONTEXT_MAJOR_VERSION  17
#define SDL_GL_CONTEXT_MINOR_VERSION  18
#define SDL_GL_CONTEXT_PROFILE_MASK   21
#define SDL_GL_CONTEXT_PROFILE_ES     0x0004
#define SDL_QUIT_EVENT                0x100
#define SDL_KEYDOWN_EVENT             0x300
#define SDLK_ESCAPE                   27
#define SDLK_q                        'q'

#define EGL_NONE                      0x3038
#define EGL_RED_SIZE                  0x3024
#define EGL_GREEN_SIZE                0x3023
#define EGL_BLUE_SIZE                 0x3022
#define EGL_ALPHA_SIZE                0x3021
#define EGL_DEPTH_SIZE                0x3025
#define EGL_STENCIL_SIZE              0x3026
#define EGL_SURFACE_TYPE              0x3033
#define EGL_PBUFFER_BIT               0x0001
#define EGL_RENDERABLE_TYPE           0x3040
#define EGL_OPENGL_ES2_BIT            0x0004
#define EGL_WIDTH                     0x3057
#define EGL_HEIGHT                    0x3056
#define EGL_CONTEXT_CLIENT_VERSION    0x3098
#define EGL_OPENGL_ES_API             0x30A0
#define EGL_PLATFORM_SURFACELESS_MESA 0x31DD

typedef struct SDL_Event {
    unsigned type;
    unsigned char rest[52];
} SDL_Event;

static void *g_sdl;
static void *g_window;
static void *g_ctx;
static int g_headless = 1;

static void *g_egl;
static void *g_egl_dpy;
static void *g_egl_surf;
static void *g_egl_ctx;

static int (*p_SDL_Init)(unsigned);
static void (*p_SDL_Quit)(void);
static const char *(*p_SDL_GetError)(void);
static int (*p_SDL_GL_SetAttribute)(int, int);
static void *(*p_SDL_CreateWindow)(const char *, int, int, int, int, unsigned);
static void *(*p_SDL_GL_CreateContext)(void *);
static int (*p_SDL_GL_MakeCurrent)(void *, void *);
static void (*p_SDL_GL_SwapWindow)(void *);
static int (*p_SDL_GL_SetSwapInterval)(int);
static int (*p_SDL_PollEvent)(SDL_Event *);
static void (*p_SDL_DestroyWindow)(void *);
static void (*p_SDL_GL_DeleteContext)(void *);
static void *(*p_SDL_GL_GetProcAddress)(const char *);
static void *g_gles;

#define SYM(name) do { \
    p_##name = dlsym(g_sdl, #name); \
    if (!p_##name) { printf("[video] SDL missing %s\n", #name); return 0; } \
} while (0)

static int init_headless_egl(int width, int height)
{
    g_egl = dlopen("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!g_egl) g_egl = dlopen("libEGL.so", RTLD_NOW | RTLD_GLOBAL);
    if (!g_egl) {
        printf("[video] headless sem libEGL (%s)\n", dlerror());
        return 0;
    }
    void *(*eglGetDisplay)(void *) = dlsym(g_egl, "eglGetDisplay");
    void *(*eglGetPlatformDisplay)(unsigned int, void *, const intptr_t *) = dlsym(g_egl, "eglGetPlatformDisplay");
    unsigned int (*eglInitialize)(void *, int *, int *) = dlsym(g_egl, "eglInitialize");
    unsigned int (*eglBindAPI)(unsigned int) = dlsym(g_egl, "eglBindAPI");
    unsigned int (*eglChooseConfig)(void *, const int *, void **, int, int *) = dlsym(g_egl, "eglChooseConfig");
    void *(*eglCreatePbufferSurface)(void *, void *, const int *) = dlsym(g_egl, "eglCreatePbufferSurface");
    void *(*eglCreateContext)(void *, void *, void *, const int *) = dlsym(g_egl, "eglCreateContext");
    unsigned int (*eglMakeCurrent)(void *, void *, void *, void *) = dlsym(g_egl, "eglMakeCurrent");
    int (*eglGetError)(void) = dlsym(g_egl, "eglGetError");

    if (!eglInitialize || !eglChooseConfig ||
        !eglCreatePbufferSurface || !eglCreateContext || !eglMakeCurrent) {
        printf("[video] headless EGL simbolos incompletos\n");
        return 0;
    }
    int maj = 0, min = 0;
    if (eglGetPlatformDisplay) {
        g_egl_dpy = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, NULL, NULL);
    }
    if (!g_egl_dpy || !eglInitialize(g_egl_dpy, &maj, &min)) {
        g_egl_dpy = eglGetDisplay ? eglGetDisplay(NULL) : NULL;
        if (!g_egl_dpy || !eglInitialize(g_egl_dpy, &maj, &min)) {
            printf("[video] eglInitialize falhou (err=0x%x)\n", eglGetError ? eglGetError() : 0);
            return 0;
        }
    }
    if (eglBindAPI) eglBindAPI(EGL_OPENGL_ES_API);

    const int cfg_attr[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 16, EGL_STENCIL_SIZE, 8,
        EGL_NONE
    };
    void *cfg = NULL;
    int num_cfg = 0;
    if (!eglChooseConfig(g_egl_dpy, cfg_attr, &cfg, 1, &num_cfg) || num_cfg < 1) {
        printf("[video] eglChooseConfig falhou (err=0x%x)\n", eglGetError ? eglGetError() : 0);
        return 0;
    }
    const int pb_attr[] = { EGL_WIDTH, width, EGL_HEIGHT, height, EGL_NONE };
    g_egl_surf = eglCreatePbufferSurface(g_egl_dpy, cfg, pb_attr);
    const int ctx_attr[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    g_egl_ctx = eglCreateContext(g_egl_dpy, cfg, NULL, ctx_attr);
    if (!g_egl_surf || !g_egl_ctx || !eglMakeCurrent(g_egl_dpy, g_egl_surf, g_egl_surf, g_egl_ctx)) {
        printf("[video] eglMakeCurrent pbuffer falhou (err=0x%x)\n", eglGetError ? eglGetError() : 0);
        return 0;
    }
    printf("[video] headless EGL %d.%d pbuffer %dx%d + GLES2 pronto\n", maj, min, width, height);
    return 1;
}

int video_init(int width, int height, int headless)
{
    g_headless = 1;
    extern int g_vid_w, g_vid_h; g_vid_w = width; g_vid_h = height;
    if (headless) {
        init_headless_egl(width, height);
        return 1;
    }
    const char *names[] = {"libSDL2-2.0.so.0", "libSDL2.so", NULL};
    for (int i = 0; names[i] && !g_sdl; i++)
        g_sdl = dlopen(names[i], RTLD_NOW | RTLD_GLOBAL);
    if (!g_sdl) {
        printf("[video] SDL2 not found (%s); headless fallback\n", dlerror());
        init_headless_egl(width, height);
        return 1;
    }
    SYM(SDL_Init); SYM(SDL_Quit); SYM(SDL_GetError);
    SYM(SDL_GL_SetAttribute); SYM(SDL_CreateWindow);
    SYM(SDL_GL_CreateContext); SYM(SDL_GL_MakeCurrent);
    SYM(SDL_GL_SwapWindow); SYM(SDL_PollEvent);
    SYM(SDL_DestroyWindow); SYM(SDL_GL_DeleteContext);
    p_SDL_GL_GetProcAddress = dlsym(g_sdl, "SDL_GL_GetProcAddress");
    p_SDL_GL_SetSwapInterval = dlsym(g_sdl, "SDL_GL_SetSwapInterval");

    if (p_SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        printf("[video] SDL_Init failed: %s; headless fallback\n", p_SDL_GetError());
        init_headless_egl(width, height);
        return 1;
    }
    p_SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    p_SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    p_SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    p_SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    p_SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    p_SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    p_SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
    p_SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    p_SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    p_SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    g_window = p_SDL_CreateWindow("Booster Ports / Emuladores",
                                  SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  width, height,
                                  SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!g_window) {
        printf("[video] SDL_CreateWindow failed: %s; headless fallback\n", p_SDL_GetError());
        init_headless_egl(width, height);
        return 1;
    }
    g_ctx = p_SDL_GL_CreateContext(g_window);
    if (!g_ctx) {
        printf("[video] SDL_GL_CreateContext failed: %s; headless fallback\n", p_SDL_GetError());
        init_headless_egl(width, height);
        return 1;
    }
    p_SDL_GL_MakeCurrent(g_window, g_ctx);
    g_headless = 0;
    printf("[video] SDL2 window %dx%d + GLES2 context ready\n", width, height);
    return 1;
}

void *video_gl_proc(const char *name)
{
    void *fn = NULL;
    if (p_SDL_GL_GetProcAddress) {
        fn = p_SDL_GL_GetProcAddress(name);
        if (fn) { static int logged; if (!logged) { logged=1; printf("[video] GLES2 via SDL_GL_GetProcAddress\n"); } return fn; }
    }
    if (!g_gles) {
        const char *names[] = {"libGLESv2.so.2", "libGLESv2.so", "libmali.so.0", "libmali.so", "libGLESv2_CM.so", NULL};
        for (int i = 0; names[i] && !g_gles; i++)
            g_gles = dlopen(names[i], RTLD_NOW | RTLD_GLOBAL);
    }
    if (g_gles && (fn = dlsym(g_gles, name)) != NULL) { static int logged; if (!logged) { logged=1; printf("[video] GLES2 via libGLESv2/libmali dlopen\n"); } return fn; }
    if (!g_egl) {
        g_egl = dlopen("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
        if (!g_egl) g_egl = dlopen("libEGL.so", RTLD_NOW | RTLD_GLOBAL);
    }
    if (g_egl) {
        void *(*eglGetProcAddress)(const char *) = dlsym(g_egl, "eglGetProcAddress");
        if (eglGetProcAddress && (fn = eglGetProcAddress(name)) != NULL) return fn;
        if ((fn = dlsym(g_egl, name)) != NULL) return fn;
    }
    return dlsym(RTLD_DEFAULT, name);
}

void video_swap(void)
{
    if (!g_headless && g_window) {
        p_SDL_GL_SwapWindow(g_window);
    } else if (g_egl && g_egl_dpy && g_egl_surf) {
        unsigned int (*eglSwapBuffers)(void *, void *) = dlsym(g_egl, "eglSwapBuffers");
        if (eglSwapBuffers) eglSwapBuffers(g_egl_dpy, g_egl_surf);
    }
}

int video_poll_quit(void)
{
    if (g_headless) return 0;
    SDL_Event ev;
    while (p_SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT_EVENT) return 1;
        if (ev.type == SDL_KEYDOWN_EVENT) {
            int sym;
            memcpy(&sym, ev.rest + 16, sizeof(sym));
            if (sym == SDLK_ESCAPE || sym == SDLK_q) return 1;
        }
    }
    return 0;
}

void video_clear_black(void)
{

    void (*glViewport_fn)(int,int,int,int) = video_gl_proc("glViewport");
    void (*glClearColor_fn)(float,float,float,float) = video_gl_proc("glClearColor");
    void (*glClear_fn)(unsigned) = video_gl_proc("glClear");
    void (*glFinish_fn)(void) = video_gl_proc("glFinish");
    if (!glClearColor_fn || !glClear_fn) return;
    if (glViewport_fn) glViewport_fn(0, 0, g_vid_w, g_vid_h);
    for (int i = 0; i < 2; i++) {
        glClearColor_fn(0.0f, 0.0f, 0.0f, 1.0f);
        glClear_fn(0x00004000u );
        if (glFinish_fn) glFinish_fn();
        video_swap();
    }
    if (glFinish_fn) glFinish_fn();
    printf("[video] tela limpa de preto antes de fechar\n");
}

void video_shutdown(void)
{
    if (!g_headless) {
        video_set_vsync(1);
        video_clear_black();
        if (g_window && p_SDL_GL_MakeCurrent) p_SDL_GL_MakeCurrent(g_window, NULL);
        if (g_ctx) p_SDL_GL_DeleteContext(g_ctx);
        if (g_window) p_SDL_DestroyWindow(g_window);
        p_SDL_Quit();
        g_ctx = g_window = NULL;
    }
    g_headless = 1;
}

int video_is_headless(void) { return g_headless; }

int video_set_vsync(int on)
{
    if (!g_headless && p_SDL_GL_SetSwapInterval)
        return p_SDL_GL_SetSwapInterval(on ? 1 : 0) == 0;
    if (g_egl && g_egl_dpy) {
        unsigned int (*eglSwapInterval)(void *, int) = dlsym(g_egl, "eglSwapInterval");
        if (eglSwapInterval) return eglSwapInterval(g_egl_dpy, on ? 1 : 0) != 0;
    }
    return 0;
}

#include <stdlib.h>

#define GL_RGBA_V20          0x1908
#define GL_UNSIGNED_BYTE_V20 0x1401

int g_vid_w = 640, g_vid_h = 480;

static void shot_be32(FILE *f, uint32_t v)
{
    unsigned char b[4] = {(unsigned char)(v >> 24), (unsigned char)(v >> 16),
                          (unsigned char)(v >> 8), (unsigned char)v};
    fwrite(b, 1, 4, f);
}

static void shot_chunk(FILE *f, const char *type,
                       const unsigned char *data, size_t len)
{
    shot_be32(f, (uint32_t)len);
    fwrite(type, 1, 4, f);
    if (len) fwrite(data, 1, len, f);
    uint32_t crc = 0xFFFFFFFFu;
    const unsigned char *parts[2] = {(const unsigned char *)type, data};
    size_t lens[2] = {4, len};
    for (int pi = 0; pi < 2; pi++)
        for (size_t i = 0; i < lens[pi]; i++) {
            crc ^= parts[pi][i];
            for (int k = 0; k < 8; k++)
                crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)-(int)(crc & 1));
        }
    shot_be32(f, crc ^ 0xFFFFFFFFu);
}

int video_screenshot(const char *path)
{
    void (*glFinish_fn)(void) = video_gl_proc("glFinish");
    void (*glReadPixels_fn)(int, int, int, int, unsigned, unsigned, void *) =
        video_gl_proc("glReadPixels");
    unsigned (*glGetError_fn)(void) = video_gl_proc("glGetError");
    if (!glReadPixels_fn) {
        printf("[video] screenshot: glReadPixels nao encontrado\n");
        return 0;
    }
    int w = g_vid_w, h = g_vid_h;
    unsigned char *px = malloc((size_t)w * h * 4);
    if (!px) return 0;
    if (glFinish_fn) glFinish_fn();
    glReadPixels_fn(0, 0, w, h, GL_RGBA_V20, GL_UNSIGNED_BYTE_V20, px);
    unsigned err = glGetError_fn ? glGetError_fn() : 0;
    if (err) printf("[video] screenshot: glGetError=0x%x\n", err);

    long long soma = 0;
    long nao_pretos = 0;
    for (long i = 0; i < (long)w * h; i++) {
        int r = px[i * 4], g = px[i * 4 + 1], b = px[i * 4 + 2];
        soma += r + g + b;
        if (r + g + b > 24) nao_pretos++;
    }

    FILE *f = fopen(path, "wb");
    if (!f) { free(px); printf("[video] screenshot: nao abriu %s\n", path); return 0; }
    static const unsigned char sig[8] = {137,80,78,71,13,10,26,10};
    fwrite(sig, 1, 8, f);
    unsigned char ihdr[13] = {
        (unsigned char)(w >> 24), (unsigned char)(w >> 16),
        (unsigned char)(w >> 8), (unsigned char)w,
        (unsigned char)(h >> 24), (unsigned char)(h >> 16),
        (unsigned char)(h >> 8), (unsigned char)h,
        8, 6, 0, 0, 0
    };
    shot_chunk(f, "IHDR", ihdr, sizeof(ihdr));

    size_t row = 1 + (size_t)w * 4;
    size_t raw_len = row * (size_t)h;
    unsigned char *raw = malloc(raw_len);
    if (!raw) { fclose(f); free(px); return 0; }
    for (int y = 0; y < h; y++) {
        unsigned char *dst = raw + (size_t)y * row;
        dst[0] = 0;
        memcpy(dst + 1, px + (size_t)(h - 1 - y) * w * 4, (size_t)w * 4);
        for (int x = 0; x < w; x++) dst[1 + x * 4 + 3] = 255;
    }
    size_t idat_len = 2 + raw_len + (raw_len / 65535 + 1) * 5 + 4;
    unsigned char *idat = malloc(idat_len);
    if (!idat) { fclose(f); free(px); free(raw); return 0; }
    size_t o = 0;
    idat[o++] = 0x78; idat[o++] = 0x01;
    uint32_t aa = 1, ab = 0;
    size_t done = 0;
    while (done < raw_len) {
        size_t block = raw_len - done;
        if (block > 65535) block = 65535;
        int last = (done + block == raw_len);
        idat[o++] = last ? 1 : 0;
        idat[o++] = (unsigned char)(block & 0xFF);
        idat[o++] = (unsigned char)(block >> 8);
        idat[o++] = (unsigned char)(~block & 0xFF);
        idat[o++] = (unsigned char)((~block >> 8) & 0xFF);
        memcpy(idat + o, raw + done, block);
        for (size_t i = 0; i < block; i++) {
            aa = (aa + raw[done + i]) % 65521;
            ab = (ab + aa) % 65521;
        }
        o += block;
        done += block;
    }
    uint32_t adler = (ab << 16) | aa;
    idat[o++] = (unsigned char)(adler >> 24);
    idat[o++] = (unsigned char)(adler >> 16);
    idat[o++] = (unsigned char)(adler >> 8);
    idat[o++] = (unsigned char)adler;
    shot_chunk(f, "IDAT", idat, o);
    shot_chunk(f, "IEND", NULL, 0);
    int ok = fclose(f) == 0;
    printf("[video] screenshot %s %dx%d media_rgb=%lld nao_pretos=%ld/%ld %s\n",
           path, w, h, soma / ((long long)w * h * 3),
           nao_pretos, (long)w * h, ok ? "OK" : "FALHOU");
    free(px); free(raw); free(idat);
    return ok;
}
