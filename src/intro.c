#define _GNU_SOURCE
#include "intro.h"
#include "video.h"
#include <dlfcn.h>
#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef int (*uncompress_fn)(unsigned char *, unsigned long *,
                             const unsigned char *, unsigned long);

static uint32_t be32(const unsigned char *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 |
           (uint32_t)p[2] << 8 | p[3];
}

unsigned char *yuki_png_load_rgba(const char *path, int *out_w, int *out_h)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *data = malloc(size);
    if (!data || fread(data, 1, size, f) != (size_t)size) {
        fclose(f); free(data); return NULL;
    }
    fclose(f);
    if (size < 8 || memcmp(data, "\x89PNG\r\n\x1a\n", 8)) {
        free(data); return NULL;
    }
    int w = 0, h = 0, depth = 0, color = 0, interlace = 0;
    unsigned char *idat = NULL;
    size_t idat_len = 0;
    for (long i = 8; i + 12 <= size;) {
        uint32_t len = be32(data + i);
        const unsigned char *type = data + i + 4;
        const unsigned char *chunk = data + i + 8;
        if (i + 12 + (long)len > size) break;
        if (!memcmp(type, "IHDR", 4) && len >= 13) {
            w = (int)be32(chunk); h = (int)be32(chunk + 4);
            depth = chunk[8]; color = chunk[9]; interlace = chunk[12];
        } else if (!memcmp(type, "IDAT", 4)) {
            idat = realloc(idat, idat_len + len);
            memcpy(idat + idat_len, chunk, len);
            idat_len += len;
        } else if (!memcmp(type, "IEND", 4)) break;
        i += 12 + len;
    }
    free(data);
    int channels = color == 6 ? 4 : color == 2 ? 3 : color == 0 ? 1 : 0;
    if (!w || !h || depth != 8 || !channels || interlace || !idat) {
        printf("[intro] unsupported PNG (%dx%d depth %d color %d "
               "interlace %d)\n", w, h, depth, color, interlace);
        free(idat);
        return NULL;
    }
    uncompress_fn p_uncompress = dlsym(RTLD_DEFAULT, "uncompress");
    if (!p_uncompress) {
        void *z = dlopen("libz.so.1", RTLD_NOW | RTLD_GLOBAL);
        if (z) p_uncompress = dlsym(z, "uncompress");
    }
    if (!p_uncompress) { free(idat); return NULL; }
    size_t stride = (size_t)w * channels;
    unsigned long raw_len = (stride + 1) * (size_t)h;
    unsigned char *raw = malloc(raw_len);
    if (!raw || p_uncompress(raw, &raw_len, idat, idat_len) != 0) {
        free(idat); free(raw); return NULL;
    }
    free(idat);

    unsigned char *rgba = malloc((size_t)w * h * 4);
    unsigned char *prev = calloc(1, stride);
    if (!rgba || !prev) { free(raw); free(rgba); free(prev); return NULL; }
    for (int y = 0; y < h; y++) {
        unsigned char *row = raw + (size_t)y * (stride + 1);
        int filter = row[0];
        unsigned char *px = row + 1;
        for (size_t x = 0; x < stride; x++) {
            int a = x >= (size_t)channels ? px[x - channels] : 0;
            int b = prev[x];
            int c = x >= (size_t)channels ? prev[x - channels] : 0;
            int v = px[x];
            switch (filter) {
            case 0: break;
            case 1: v += a; break;
            case 2: v += b; break;
            case 3: v += (a + b) / 2; break;
            case 4: {
                int p = a + b - c;
                int pa = abs(p - a), pb = abs(p - b), pc = abs(p - c);
                v += (pa <= pb && pa <= pc) ? a : pb <= pc ? b : c;
                break;
            }
            default: free(raw); free(rgba); free(prev); return NULL;
            }
            px[x] = (unsigned char)v;
        }
        for (int x = 0; x < w; x++) {
            unsigned char *dst = rgba + ((size_t)y * w + x) * 4;
            unsigned char *src = px + (size_t)x * channels;
            if (channels == 4) memcpy(dst, src, 4);
            else if (channels == 3) {
                dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2];
                dst[3] = 255;
            } else {
                dst[0] = dst[1] = dst[2] = src[0]; dst[3] = 255;
            }
        }
        memcpy(prev, px, stride);
    }
    free(raw); free(prev);
    *out_w = w; *out_h = h;
    return rgba;
}

typedef unsigned GLenum_t;
static void (*p_glViewport)(int, int, int, int);
static void (*p_glClearColor)(float, float, float, float);
static void (*p_glClear)(unsigned);
static void (*p_glEnable)(unsigned);
static void (*p_glDisable)(unsigned);
static void (*p_glBlendFunc)(unsigned, unsigned);
static void (*p_glGenTextures)(int, unsigned *);
static void (*p_glBindTexture)(unsigned, unsigned);
static void (*p_glTexParameteri)(unsigned, unsigned, int);
static void (*p_glTexImage2D)(unsigned, int, int, int, int, int,
                              unsigned, unsigned, const void *);
static unsigned (*p_glCreateShader)(unsigned);
static void (*p_glShaderSource)(unsigned, int, const char *const *,
                               const int *);
static void (*p_glCompileShader)(unsigned);
static unsigned (*p_glCreateProgram)(void);
static void (*p_glAttachShader)(unsigned, unsigned);
static void (*p_glLinkProgram)(unsigned);
static void (*p_glUseProgram)(unsigned);
static int (*p_glGetAttribLocation)(unsigned, const char *);
static int (*p_glGetUniformLocation)(unsigned, const char *);
static void (*p_glUniform1f)(int, float);
static void (*p_glUniform1i)(int, int);
static void (*p_glEnableVertexAttribArray)(unsigned);
static void (*p_glVertexAttribPointer)(unsigned, int, unsigned, unsigned,
                                       int, const void *);
static void (*p_glDrawArrays)(unsigned, int, int);
static void (*p_glDeleteTextures)(int, const unsigned *);
static void (*p_glDeleteProgram)(unsigned);

#define GL_TEXTURE_2D_ 0x0DE1
#define GL_RGBA_ 0x1908
#define GL_UNSIGNED_BYTE_ 0x1401
#define GL_FLOAT_ 0x1406
#define GL_TRIANGLE_STRIP_ 0x0005
#define GL_COLOR_BUFFER_BIT_ 0x4000
#define GL_BLEND_ 0x0BE2
#define GL_SRC_ALPHA_ 0x0302
#define GL_ONE_MINUS_SRC_ALPHA_ 0x0303
#define GL_VERTEX_SHADER_ 0x8B31
#define GL_FRAGMENT_SHADER_ 0x8B30
#define GL_TEXTURE_MIN_FILTER_ 0x2801
#define GL_TEXTURE_MAG_FILTER_ 0x2800
#define GL_LINEAR_ 0x2601
#define GL_TEXTURE_WRAP_S_ 0x2802
#define GL_TEXTURE_WRAP_T_ 0x2803
#define GL_CLAMP_TO_EDGE_ 0x812F

static int gl_resolve(void)
{
#define R(name) do { p_##name = video_gl_proc(#name); \
                     if (!p_##name) { fprintf(stderr, "GLES2 nao resolvido: %s\n", #name); return 0; } } while (0)
    R(glViewport); R(glClearColor); R(glClear); R(glEnable); R(glDisable);
    R(glBlendFunc); R(glGenTextures); R(glBindTexture); R(glTexParameteri);
    R(glTexImage2D); R(glCreateShader); R(glShaderSource);
    R(glCompileShader); R(glCreateProgram); R(glAttachShader);
    R(glLinkProgram); R(glUseProgram); R(glGetAttribLocation);
    R(glGetUniformLocation); R(glUniform1f); R(glUniform1i);
    R(glEnableVertexAttribArray); R(glVertexAttribPointer);
    R(glDrawArrays); R(glDeleteTextures); R(glDeleteProgram);
#undef R
    return 1;
}

static unsigned make_program(void)
{
    static const char *vs =
        "attribute vec2 pos; attribute vec2 uv; varying vec2 v_uv;"
        "void main(){ v_uv=uv; gl_Position=vec4(pos,0.0,1.0); }";
    static const char *fs =
        "precision mediump float; varying vec2 v_uv;"
        "uniform sampler2D tex; uniform float alpha;"
        "void main(){ vec4 c=texture2D(tex,v_uv);"
        " gl_FragColor=vec4(c.rgb, c.a*alpha); }";
    unsigned v = p_glCreateShader(GL_VERTEX_SHADER_);
    p_glShaderSource(v, 1, &vs, NULL); p_glCompileShader(v);
    unsigned f = p_glCreateShader(GL_FRAGMENT_SHADER_);
    p_glShaderSource(f, 1, &fs, NULL); p_glCompileShader(f);
    unsigned prog = p_glCreateProgram();
    p_glAttachShader(prog, v); p_glAttachShader(prog, f);
    p_glLinkProgram(prog);
    return prog;
}

static int skip_pressed(void)
{
    static int (*p_poll)(void *);
    static int tried;
    if (!tried) {
        tried = 1;
        void *sdl = dlopen("libSDL2-2.0.so.0", RTLD_NOW | RTLD_GLOBAL);
        if (sdl) p_poll = dlsym(sdl, "SDL_PollEvent");
    }
    if (p_poll) {
        unsigned char ev[56];
        while (p_poll(ev)) {
            unsigned type;
            memcpy(&type, ev, 4);
            if (type == 0x300 || type == 0x651 || type == 0x100)
                return 1;
        }
    }
    static int fds[8], nfds = -1;
    if (nfds < 0) {
        nfds = 0;
        DIR *d = opendir("/dev/input");
        if (d) {
            struct dirent *ent;
            while ((ent = readdir(d)) && nfds < 8) {
                if (strncmp(ent->d_name, "event", 5)) continue;
                char path[300];
                snprintf(path, sizeof(path), "/dev/input/%s", ent->d_name);
                int fd = open(path, O_RDONLY | O_NONBLOCK);
                if (fd >= 0) fds[nfds++] = fd;
            }
            closedir(d);
        }
    }
    for (int i = 0; i < nfds; i++) {
        struct input_event ev;
        while (read(fds[i], &ev, sizeof(ev)) == (ssize_t)sizeof(ev))
            if (ev.type == EV_KEY && ev.value == 1) return 1;
    }
    return 0;
}

void intro_show(const char *png_path, int width, int height)
{
    if (video_is_headless()) {
        printf("[intro] headless: skipping YUKI BITS intro\n");
        return;
    }
    int lw = 0, lh = 0;
    unsigned char *rgba = yuki_png_load_rgba(png_path, &lw, &lh);
    if (!rgba) {
        printf("[intro] logo %s not loaded; skipping intro\n", png_path);
        return;
    }
    if (!gl_resolve()) {
        printf("[intro] GLES2 symbols missing; skipping intro\n");
        free(rgba);
        return;
    }
    unsigned tex = 0;
    p_glGenTextures(1, &tex);
    p_glBindTexture(GL_TEXTURE_2D_, tex);
    p_glTexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MIN_FILTER_, GL_LINEAR_);
    p_glTexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MAG_FILTER_, GL_LINEAR_);
    p_glTexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_S_, GL_CLAMP_TO_EDGE_);
    p_glTexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_T_, GL_CLAMP_TO_EDGE_);
    p_glTexImage2D(GL_TEXTURE_2D_, 0, GL_RGBA_, lw, lh, 0, GL_RGBA_,
                   GL_UNSIGNED_BYTE_, rgba);
    free(rgba);
    unsigned prog = make_program();
    int a_pos = p_glGetAttribLocation(prog, "pos");
    int a_uv = p_glGetAttribLocation(prog, "uv");
    int u_tex = p_glGetUniformLocation(prog, "tex");
    int u_alpha = p_glGetUniformLocation(prog, "alpha");

    float screen_aspect = (float)width / (float)height;
    float logo_aspect = (float)lw / (float)lh;
    float base_x = 0.86f, base_y = 0.86f;
    if (logo_aspect > screen_aspect) base_y = 0.86f * screen_aspect / logo_aspect;
    else base_x = 0.86f * logo_aspect / screen_aspect;

    printf("[intro] YUKI BITS intro (logo %dx%d, any button skips)\n",
           lw, lh);
    const double total = 3.6;
    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);

    while (skip_pressed()) { }
    for (;;) {
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        double t = (now.tv_sec - start.tv_sec) +
                   (now.tv_nsec - start.tv_nsec) / 1e9;
        if (t >= total) break;
        if (t > 0.35 && skip_pressed()) {
            printf("[intro] skipped at %.2fs\n", t);
            break;
        }
        float alpha = t < 0.7 ? (float)(t / 0.7)
                      : t > total - 0.7 ? (float)((total - t) / 0.7) : 1.0f;
        float zoom = 0.92f + 0.08f * (float)(t / total);
        float x = base_x * zoom, y = base_y * zoom;
        float verts[] = {
            -x, -y, 0, 1,   x, -y, 1, 1,   -x, y, 0, 0,   x, y, 1, 0
        };
        p_glViewport(0, 0, width, height);
        p_glClearColor(0, 0, 0, 1);
        p_glClear(GL_COLOR_BUFFER_BIT_);
        p_glEnable(GL_BLEND_);
        p_glBlendFunc(GL_SRC_ALPHA_, GL_ONE_MINUS_SRC_ALPHA_);
        p_glUseProgram(prog);
        p_glBindTexture(GL_TEXTURE_2D_, tex);
        p_glUniform1i(u_tex, 0);
        p_glUniform1f(u_alpha, alpha);
        p_glEnableVertexAttribArray(a_pos);
        p_glEnableVertexAttribArray(a_uv);
        p_glVertexAttribPointer(a_pos, 2, GL_FLOAT_, 0, 16, verts);
        p_glVertexAttribPointer(a_uv, 2, GL_FLOAT_, 0, 16, verts + 2);
        p_glDrawArrays(GL_TRIANGLE_STRIP_, 0, 4);
        p_glDisable(GL_BLEND_);
        video_swap();
        struct timespec ts = {0, 16 * 1000 * 1000};
        nanosleep(&ts, NULL);
    }
    p_glDeleteTextures(1, &tex);
    p_glDeleteProgram(prog);
    printf("[intro] done\n");
}
