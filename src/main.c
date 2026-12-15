#define _GNU_SOURCE
#include "video.h"
#include "intro.h"
#include <ctype.h>
#include <errno.h>
#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <glob.h>
#include <linux/input.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include <math.h>
#include <signal.h>
#include <sys/utsname.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sched.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <pthread.h>

typedef struct { int cp; unsigned char rows[5]; } glyph_t;
static const glyph_t g_font[] = {
    {'A',{2,5,7,5,5}},{'B',{6,5,6,5,6}},{'C',{3,4,4,4,3}},
    {'D',{6,5,5,5,6}},{'E',{7,4,6,4,7}},{'F',{7,4,6,4,4}},
    {'G',{3,4,5,5,3}},{'H',{5,5,7,5,5}},{'I',{7,2,2,2,7}},
    {'J',{1,1,1,5,2}},{'K',{5,5,6,5,5}},{'L',{4,4,4,4,7}},
    {'M',{5,7,7,5,5}},{'N',{5,7,7,7,5}},{'O',{2,5,5,5,2}},
    {'P',{6,5,6,4,4}},{'Q',{2,5,5,6,3}},{'R',{6,5,6,5,5}},
    {'S',{3,4,2,1,6}},{'T',{7,2,2,2,2}},{'U',{5,5,5,5,7}},
    {'V',{5,5,5,5,2}},{'W',{5,5,7,7,5}},{'X',{5,5,2,5,5}},
    {'Y',{5,5,2,2,2}},{'Z',{7,1,2,4,7}},
    {'0',{7,5,5,5,7}},{'1',{2,6,2,2,7}},{'2',{6,1,2,4,7}},
    {'3',{6,1,2,1,6}},{'4',{5,5,7,1,1}},{'5',{7,4,6,1,6}},
    {'6',{3,4,6,5,2}},{'7',{7,1,2,2,2}},{'8',{2,5,2,5,2}},
    {'9',{2,5,3,1,6}},
    {' ',{0,0,0,0,0}},{'.',{0,0,0,0,2}},{',',{0,0,0,2,4}},
    {'!',{2,2,2,0,2}},{'?',{6,1,2,0,2}},{':',{0,2,0,2,0}},
    {'/',{1,1,2,4,4}},{'-',{0,0,7,0,0}},{'+',{0,2,7,2,0}},
    {'(',{1,2,2,2,1}},{')',{4,2,2,2,4}},{'=',{0,7,0,7,0}},
    {'<',{1,2,4,2,1}},{'>',{4,2,1,2,4}},{'%',{5,1,2,4,5}},
    {'_',{0,0,0,0,7}},{'^',{2,5,0,0,0}},{'[',{3,2,2,2,3}},
    {']',{6,2,2,2,6}},{'*',{5,2,5,0,0}},
    {0x410,{2,5,7,5,5}},{0x411,{7,4,6,5,6}},{0x412,{6,5,6,5,6}},
    {0x413,{7,4,4,4,4}},{0x414,{2,5,5,7,5}},{0x415,{7,4,6,4,7}},
    {0x401,{7,4,6,4,7}},{0x416,{5,5,2,5,5}},{0x417,{6,1,2,1,6}},
    {0x418,{5,5,7,7,5}},{0x419,{5,5,7,7,5}},{0x41A,{5,5,6,5,5}},
    {0x41B,{3,5,5,5,5}},{0x41C,{5,7,7,5,5}},{0x41D,{5,5,7,5,5}},
    {0x41E,{2,5,5,5,2}},{0x41F,{7,5,5,5,5}},{0x420,{6,5,6,4,4}},
    {0x421,{3,4,4,4,3}},{0x422,{7,2,2,2,2}},{0x423,{5,5,2,2,2}},
    {0x424,{2,7,7,7,2}},{0x425,{5,5,2,5,5}},{0x426,{5,5,5,7,1}},
    {0x427,{5,5,7,1,1}},{0x428,{5,5,5,7,7}},{0x429,{5,5,5,7,3}},
    {0x42A,{6,4,6,5,6}},{0x42B,{5,5,6,5,6}},{0x42C,{4,4,6,5,6}},
    {0x42D,{6,1,6,1,6}},{0x42E,{5,6,5,6,5}},{0x42F,{3,5,3,5,5}},
};
static int utf8_next(const char **sp)
{
    const unsigned char *s = (const unsigned char *)*sp;
    int cp;
    if (!*s) return 0;
    if (*s < 0x80) { cp = *s; *sp += 1; }
    else if ((*s & 0xE0) == 0xC0 && (s[1] & 0xC0) == 0x80) {
        cp = ((*s & 0x1F) << 6) | (s[1] & 0x3F); *sp += 2;
    } else if ((*s & 0xF0) == 0xE0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        cp = ((*s & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F); *sp += 3;
    } else { cp = '?'; *sp += 1; }
    if (cp >= 'a' && cp <= 'z') cp -= 32;
    if (cp >= 0x430 && cp <= 0x44F) cp -= 32;
    if (cp == 0x451) cp = 0x401;
    if ((cp >= 0xC0 && cp <= 0xC5) || (cp >= 0xE0 && cp <= 0xE5)) cp = 'A';
    else if (cp == 0xC7 || cp == 0xE7) cp = 'C';
    else if ((cp >= 0xC8 && cp <= 0xCB) || (cp >= 0xE8 && cp <= 0xEB)) cp = 'E';
    else if ((cp >= 0xCC && cp <= 0xCF) || (cp >= 0xEC && cp <= 0xEF)) cp = 'I';
    else if (cp == 0xD1 || cp == 0xF1) cp = 'N';
    else if ((cp >= 0xD2 && cp <= 0xD6) || (cp >= 0xF2 && cp <= 0xF6)) cp = 'O';
    else if ((cp >= 0xD9 && cp <= 0xDC) || (cp >= 0xF9 && cp <= 0xFC)) cp = 'U';
    else if (cp == 0xDD || cp == 0xFD || cp == 0xFF) cp = 'Y';
    else if (cp == 0xA1) cp = '!';
    else if (cp == 0xBF) cp = '?';
    return cp;
}
static int utf8_count(const char *s)
{
    int n = 0;
    while (*s) { utf8_next(&s); n++; }
    return n;
}
static const glyph_t *glyph_for(int cp)
{
    for (size_t i = 0; i < sizeof(g_font) / sizeof(g_font[0]); i++)
        if (g_font[i].cp == cp) return &g_font[i];
    return &g_font[36];
}

static void (*p_glViewport)(int,int,int,int);
static void (*p_glClearColor)(float,float,float,float);
static void (*p_glClear)(unsigned);
static void (*p_glEnable)(unsigned);
static void (*p_glDisable)(unsigned);
static void (*p_glBlendFunc)(unsigned,unsigned);
static void (*p_glGenTextures)(int,unsigned*);
static void (*p_glBindTexture)(unsigned,unsigned);
static void (*p_glTexParameteri)(unsigned,unsigned,int);
static void (*p_glTexImage2D)(unsigned,int,int,int,int,int,unsigned,unsigned,const void*);
static unsigned (*p_glCreateShader)(unsigned);
static void (*p_glShaderSource)(unsigned,int,const char*const*,const int*);
static void (*p_glCompileShader)(unsigned);
static unsigned (*p_glCreateProgram)(void);
static void (*p_glAttachShader)(unsigned,unsigned);
static void (*p_glLinkProgram)(unsigned);
static void (*p_glUseProgram)(unsigned);
static int (*p_glGetAttribLocation)(unsigned,const char*);
static int (*p_glGetUniformLocation)(unsigned,const char*);
static void (*p_glUniform1i)(int,int);
static void (*p_glUniform4f)(int,float,float,float,float);
static void (*p_glEnableVertexAttribArray)(unsigned);
static void (*p_glVertexAttribPointer)(unsigned,int,unsigned,unsigned,int,const void*);
static void (*p_glDrawArrays)(unsigned,int,int);
static void (*p_glDeleteTextures)(int,const unsigned*);
static void (*p_glDeleteProgram)(unsigned);
static void (*p_glFinish)(void);

#define GL_TEXTURE_2D_ 0x0DE1
#define GL_RGBA_ 0x1908
#define GL_UNSIGNED_BYTE_ 0x1401
#define GL_FLOAT_ 0x1406
#define GL_TRIANGLES_ 0x0004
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

static unsigned g_prog, g_logo_tex;
static int g_a_pos, g_a_uv, g_u_tex, g_u_color, g_u_use_tex;
static int g_w, g_h, g_logo_w, g_logo_h;

static int gl_resolve(void)
{
#define R(name) do { p_##name = video_gl_proc(#name); \
                     if (!p_##name) { fprintf(stderr, "GLES2 nao resolvido: %s\n", #name); return 0; } } while (0)
    R(glViewport); R(glClearColor); R(glClear); R(glEnable); R(glDisable);
    R(glBlendFunc); R(glGenTextures); R(glBindTexture); R(glTexParameteri);
    R(glTexImage2D); R(glCreateShader); R(glShaderSource);
    R(glCompileShader); R(glCreateProgram); R(glAttachShader);
    R(glLinkProgram); R(glUseProgram); R(glGetAttribLocation);
    R(glGetUniformLocation); R(glUniform1i); R(glUniform4f);
    R(glEnableVertexAttribArray); R(glVertexAttribPointer);
    R(glDrawArrays); R(glDeleteTextures); R(glDeleteProgram); R(glFinish);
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
        "uniform sampler2D tex; uniform vec4 color; uniform int use_tex;"
        "void main(){ if(use_tex==1){ vec4 c=texture2D(tex,v_uv);"
        " gl_FragColor=vec4(c.rgb, c.a*color.a); }"
        " else gl_FragColor=color; }";
    unsigned v = p_glCreateShader(GL_VERTEX_SHADER_);
    p_glShaderSource(v, 1, &vs, NULL); p_glCompileShader(v);
    unsigned f = p_glCreateShader(GL_FRAGMENT_SHADER_);
    p_glShaderSource(f, 1, &fs, NULL); p_glCompileShader(f);
    unsigned prog = p_glCreateProgram();
    p_glAttachShader(prog, v); p_glAttachShader(prog, f);
    p_glLinkProgram(prog);
    return prog;
}

static float nx(float x) { return x / g_w * 2.0f - 1.0f; }
static float ny(float y) { return 1.0f - y / g_h * 2.0f; }

static void draw_quad(float x, float y, float w, float h,
                      float r, float g, float b, float a, int use_tex)
{
    float verts[] = {
        nx(x),   ny(y+h), 0, 1,   nx(x+w), ny(y+h), 1, 1,  nx(x),   ny(y), 0, 0,
        nx(x+w), ny(y+h), 1, 1,   nx(x+w), ny(y),   1, 0,  nx(x),   ny(y), 0, 0,
    };
    p_glUniform4f(g_u_color, r, g, b, a);
    p_glUniform1i(g_u_use_tex, use_tex);
    if (use_tex) p_glBindTexture(GL_TEXTURE_2D_, g_logo_tex);
    p_glEnableVertexAttribArray(g_a_pos);
    p_glEnableVertexAttribArray(g_a_uv);
    p_glVertexAttribPointer(g_a_pos, 2, GL_FLOAT_, 0, 16, verts);
    p_glVertexAttribPointer(g_a_uv, 2, GL_FLOAT_, 0, 16, verts + 2);
    p_glDrawArrays(GL_TRIANGLES_, 0, 6);
}

static float text_width(const char *s, float scale)
{
    int n = utf8_count(s);
    return n ? n * 4 * scale - scale : 0;
}
static void draw_text(float x, float y, const char *s, float scale,
                      float r, float g, float b)
{
    for (int i = 0; *s; i++) {
        const glyph_t *gl = glyph_for(utf8_next(&s));
        for (int row = 0; row < 5; row++)
            for (int col = 0; col < 3; col++)
                if (gl->rows[row] & (4 >> col))
                    draw_quad(x + i * 4 * scale + col * scale,
                              y + row * scale, scale, scale, r, g, b, 1, 0);
    }
}
static void draw_text_centered(float y, const char *s, float scale,
                               float r, float g, float b)
{
    draw_text((g_w - text_width(s, scale)) / 2.0f, y, s, scale, r, g, b);
}

static char g_dir[1024]=".", g_root[512]="";
static char g_data_dir[1200]=".";
static char g_log_path[1400]="";
static int g_log_fd=-1;
static char g_msg[160]="ESCOLHA E APERTE A";
static int g_sel=0, g_status=0, g_bench=0;
static int g_explain=0, g_explain_scroll=0, g_confirm_short=0;
static int g_volume_screen=0;
static int g_intro=1;
enum{LANG_PT,LANG_EN,LANG_ES,LANG_RU,NLANG};
static int g_lang=LANG_PT,g_lang_screen=0,g_lang_sel=0,g_lang_first=0;
enum{UI_SIMPLES,UI_AVANCADO};
static int g_ui_mode=UI_AVANCADO,g_ui_screen=0,g_ui_sel=0,g_ui_first=0,g_simple_sel=0,g_simple_confirm=-1;
static void ui_load(void);
static int ui_save(int mode);
static const char*T(const char*pt,const char*en,const char*es,const char*ru){
 return g_lang==LANG_EN?en:g_lang==LANG_ES?es:g_lang==LANG_RU?ru:pt;
}
static const char*lang_code(int lang){return lang==LANG_EN?"en":lang==LANG_ES?"es":lang==LANG_RU?"ru":"pt-BR";}
static void lang_load(void);
static int lang_save(int lang);
static int g_quit=0;
static int g_bench_bruto=1;
static int g_bench_mode=0;
static int g_bench_thermal_abort=0;
static const char*bench_mode_name(void){
 if(g_bench_mode==0)return T("LEVE","LIGHT","LIGERO","ЛЁГКИЙ");
 if(g_bench_mode==1)return T("MEDIO","MEDIUM","MEDIO","СРЕДНИЙ");
 if(g_bench_mode==2)return T("PESADO","HEAVY","PESADO","ТЯЖЁЛЫЙ");
 return "DIABLO";
}
static char g_action_detail[512]="";
static int g_action_changed=0;
static int g_smart_already=0;
static char g_smart_note[640]="";
static double g_sd_read_mbs=-1;
static void smart_reset(void){g_smart_already=0;g_smart_note[0]=0;}

typedef struct{const char*name;const char*group;const char*does;const char*better;const char*notbetter;const char*gain;const char*risk;} item_t;
enum{IT_CPU,IT_CPUMAX,IT_GPU,IT_GPUMAX,IT_GPULOCK,IT_MEM,IT_IO,IT_JOGO,IT_JOGOEXTRA,IT_REDE,IT_BRILHO,IT_LIMPAR,IT_ZRAMEXTRA,IT_TEMP,IT_PRIO,IT_MONITOR,IT_BACKUP,IT_BACKUPR,IT_MUSICA,IT_VOLUME,IT_RESTAURAR,IT_STATUS,IT_OC,IT_VOLT,IT_DTB,IT_SAIR,IT_RAMAUTO,IT_RESPOSTA,IT_CPUNODORME,IT_IRQ,IT_PERFIL,IT_ANIMACAO,IT_MODOLEVE,IT_MODOMEDIO,IT_MODOPESADO,IT_EXTRAS,IT_AUDIOBUF,IT_FSTRIM,IT_TESTESD,IT_MODODIABLO,IT_FPSLEVE,IT_FPSMEDIO,IT_FPSPESADO,IT_FPSDIABLO,IT_IDIOMA,IT_INTERFACE,NITEMS};
static const item_t g_items[]={
{"CPU PERFORMANCE","cpu","CPU em performance, sem passar do teto atual.","Ajuda jogo preso na CPU.","Nao ajuda GPU, SD ou RAM.","0-15%. Zero se ja estava no teto.",""},
{"DESBLOQUEAR CPU MAX","cpumax","Libera o maior passo de CPU da tabela.","Ajuda quando o sistema limita a CPU.","Nao cria frequencia nova.","0-17% de relogio. FPS pode subir menos.","Esquenta mais e gasta mais bateria. Pode travar."},
{"GPU PERFORMANCE","gpu","GPU em performance, sem passar do teto atual.","Ajuda jogo preso na GPU.","Nao ajuda CPU, SD ou RAM.","0-15%. Zero se ja estava no teto.",""},
{"DESBLOQUEAR GPU MAX","gpumax","Libera o maior passo de GPU da tabela.","Ajuda GPU limitada pelo sistema.","Nao cria frequencia nova.","Ex.: 520 para 600 MHz = +15% de relogio.","Esquenta mais e gasta mais bateria. Pode travar."},
{"GPU TRAVADA NO MAX","gpulock","Segura a GPU no teto atual.","Evita queda quando a GPU reduz o relogio.","Nao passa do teto atual.","0-10%, com menos engasgo.","Esquenta e gasta bateria o tempo todo."},
{"MEMORIA/ZRAM + CACHE","mem","Ajusta RAM, zram e cache.","Ajuda quando a RAM aperta.","Nao cria RAM nem fecha jogo.","0-5%, mais em engasgo que em FPS.",""},
{"SD/IO + WRITEBACK","io","Ajusta leitura e escrita do cartao.","Ajuda carregamento e leitura de arquivos.","Nao conserta cartao lento.","0-5%. Carregamento pode melhorar mais.",""},
{"MODO JOGO (SERVICOS)","jogo","Para Samba e filebrowser, se estiverem ativos.","Libera CPU, RAM e rede.","Nao faz nada se ja estavam parados.","0-5%.",""},
{"MODO JOGO EXTRA","jogoextra","Para torrent, midia e Docker pelo sistema. Nao mexe no Syncthing.","Libera CPU, RAM, SD e rede.","Nao faz nada se nenhum servico estiver ativo.","0-5%.","Downloads e midia param ate restaurar."},
{"MODO AVIAO (REDE/BT)","rede","Desliga Wi-Fi e Bluetooth.","Tira rede do caminho do jogo.","Nao acelera CPU nem GPU.","0-3%. Na maioria, zero.","Sem rede e sem controle Bluetooth ate restaurar."},
{"BRILHO ECONOMIA","brilho","Baixa o brilho para perto de 60%.","Economiza bateria e esquenta menos.","Nao muda FPS.","0% de FPS.","Tela mais escura ate restaurar."},
{"CACHE SHADER/TEMP",NULL,"Apaga cache de shader que pode ser refeito.","Libera espaco e tira cache velho.","Nao apaga save, config nem ROM.","0% de FPS.","O shader recompila na proxima abertura."},
{"ZRAM EXTRA + IDLE","zramextra","Tenta deixar a zram mais rapida. Nao muda o tamanho dela.","Ajuda com RAM apertada.","Nao cria RAM.","0-5% com RAM apertada.","O sistema pode recusar com a zram em uso."},
{"MONITOR TEMPERATURA",NULL,"Mostra a temperatura. Nao muda limite nenhum.","Ajuda a saber se o calor esta segurando o jogo.","Nao esfria o aparelho.","0% de FPS.","So leitura. Nao altera o sistema."},
{"PRIORIDADE/AFINIDADE","prio","Da prioridade ao jogo que ja esta aberto.","Ajuda quando outro processo disputa CPU.","Nao faz nada sem jogo conhecido aberto.","0-5% com disputa de CPU.","O resto do sistema pode ficar lento."},
{"MONITOR AO VIVO",NULL,"Grava temperatura, relogios, RAM e servicos no relatorio.","Ajuda a achar o gargalo.","Nao muda ajuste nenhum.","0% de FPS.",""},
{"BACKUP CONFIG BOOST",NULL,"Guarda estado, botoes, musica e volume do app.","Serve antes de trocar de cartao ou testar.","Nao guarda jogo nem save.","0% de FPS.",""},
{"RESTAURAR BACKUP",NULL,"Volta a copia guardada pelo backup.","Recupera a configuracao do app.","Nao liga ajuste sozinho.","0% de FPS.",""},
{"MUSICA DO MENU","musica","Liga ou desliga a musica do menu.","So conforto no menu.","Nao muda desempenho.","0% de FPS.",""},
{"VOLUME DA MUSICA",NULL,"Ajusta o volume de 0% a 100%. Comeca em 50%.","Deixa a musica no volume certo.","Nao muda desempenho.","0% de FPS.",""},
{"DESLIGAR BOOSTER (RESTAURAR TUDO)",NULL,"Desliga todos os ajustes e volta tudo ao original.","Limpa o boost sem ir item por item.","Nao apaga backup, log, musica nem volume.","0%. Volta ao desempenho normal.",""},
{"STATUS DO APARELHO",NULL,"Mostra CPU, GPU, RAM, SD, temperatura e servicos.","Serve para conferir o estado atual.","Nao muda nada.","0% de FPS.",""},
{"OVERCLOCK (BLOQUEADO)",NULL,"Bloqueado. Nao passa da tabela do sistema.","Nada, porque nao e aplicado.","Nao e aplicado neste app.","0% aplicado.","Risco alto de calor e travamento."},
{"VOLTAGEM (BLOQUEADO)",NULL,"Bloqueado. Nao mexe em voltagem.","Nada, porque nao e aplicado.","Nao e aplicado neste app.","0% aplicado.","Pode danificar o aparelho."},
{"DTB/KERNEL (BLOQUEADO)",NULL,"Bloqueado. Nao troca DTB, kernel nem boot.","Nada, porque nao e aplicado.","Nao e aplicado neste app.","0% aplicado.","O aparelho pode nao ligar."},
{"SAIR",NULL,"Fecha o app. O que estiver ligado continua ligado.","Volta ao menu para jogar com o boost.","Nao desliga ajuste nenhum.","0% de FPS.",""},
{"RAM AUTOMATICA (2O PLANO)","ramauto","Cuida da RAM em segundo plano, so quando aperta.","Evita engasgo em jogo pesado.","Nao cria RAM nem fecha processo.","0-5% de estabilidade. FPS pode nao mudar.",""},
{"RESPOSTA TELA/SOM/CTRL","resposta","Ajusta vsync, som e controle onde o sistema permite.","Pode reduzir atraso de tela, som e controle.","Nao aumenta FPS.","0% de FPS.",""},
{"CPU SEM DORMIR","cpunodorme","Impede a CPU de entrar em descanso profundo.","Evita atraso ao acordar no meio do jogo.","Nao passa do teto de relogio.","0-3%, mais em engasgo que em FPS.","Gasta mais bateria e esquenta mais."},
{"IRQ NOS NUCLEOS CERTOS","irq","Tira interrupcoes de SD, rede e USB do nucleo principal.","Evita engasgo de leitura e rede.","Nao acelera CPU nem GPU.","0-3% em engasgo.","Pode nao ajudar em aparelho com poucos nucleos."},
{"PERFIL GLOBAL","perfil","Aplica prioridade quando um jogo conhecido abre.","Evita abrir o Booster com o jogo rodando.","Nao ajuda processo desconhecido.","0-5% com disputa de CPU.","O resto do sistema pode ficar lento."},
{"ANIMACAO DO MENU",NULL,"Liga ou desliga o fundo animado.","Menu mais simples e leve.","Nao muda FPS no jogo.","0% de FPS.",""},
{"MODO LEVE",NULL,"Liga o conjunto seguro: CPU, GPU, RAM, SD, resposta e modo jogo.","Bom ponto de partida.","Nao libera teto nem item medio/perigoso.","0-8%. Zero se ja estava no teto.",""},
{"MODO MEDIO",NULL,"Modo leve, perfil global, IRQ e modo jogo extra.","Mais estabilidade que o leve.","Nao libera CPU nem GPU MAX.","0-10%. Pode ser zero.","Fica ligado ao sair. Teste no jogo."},
{"MODO PESADO",NULL,"Modo medio, CPU/GPU MAX e GPU travada.","Usa o teto da tabela.","Nao passa da tabela.","0-20%. Pode ser zero.","Esquenta, gasta bateria e pode travar."},
{"EXTRAS LEVES GLOBAIS","extras","Desliga LED e vibracao onde o sistema permite.","Menos gasto e distracao.","Nao acelera CPU nem GPU.","0-1%.",""},
{"AUDIO BUFFER MENOR","audiobuf","Reduz o buffer de audio onde o sistema permite.","Pode reduzir atraso do som.","Nao aumenta FPS.","0% de FPS.","O som pode chiar ou cortar."},
{"FSTRIM MANUAL SD",NULL,"Roda fstrim no cartao, se o sistema tiver o comando.","Pode manter a escrita do SD mais estavel.","Nao formata nem apaga arquivo.","0-3% em escrita e carregamento.","Use com bateria boa e sem transferencia."},
{"TESTE SD/RAM GLOBAL",NULL,"Confere RAM, temperatura e SD. So leitura.","Ajuda a achar o gargalo.","Nao muda ajuste nenhum.","0% direto.",""},
{"MODO DIABLO",NULL,"Liga o pesado e os extras, um item por vez. Para se algo critico falhar ou esquentar demais.","Tira o que ainda der do aparelho.","Nao passa da tabela nem vira outro console.","0-25% na cena do teste. Pode ser zero.","Esquenta, gasta bateria e pode travar. Teste com cuidado."},
{"TESTE FPS LEVE",NULL,"Mede antes, liga o modo leve e mede de novo.","Mostra o ganho do modo leve nesta cena.","Nao mede um jogo especifico.","Normalmente 0-8%.",""},
{"TESTE FPS MEDIO",NULL,"Mede antes, liga o modo medio e mede de novo.","Mostra o ganho do modo medio nesta cena.","Nao mede um jogo especifico.","Normalmente 0-10%.","Esquenta e gasta mais que o leve."},
{"TESTE FPS PESADO",NULL,"Mede antes, liga o modo pesado e mede de novo.","Mostra o ganho do pesado nesta cena.","Nao mede um jogo especifico.","Normalmente 0-20%.","Esquenta, gasta bateria e pode travar."},
{"TESTE FPS DIABLO",NULL,"Mede antes, liga o modo diablo e mede de novo.","Mostra o teto do app nesta cena.","Nao mede um jogo especifico.","Normalmente 0-25%. Pode ser zero.","Esquenta, gasta bateria e pode travar."},
{"IDIOMA / LANGUAGE",NULL,"Troca o idioma do app.","Portugues, ingles, espanhol e russo.","Nao muda desempenho.","0% de FPS.",""},
{"INTERFACE SIMPLES/AVANCADA",NULL,"Escolhe tela simples ou menus completos.","Simples so mostra os modos. Avancado mostra tudo.","Nao muda desempenho.","0% de FPS.",""},
};

static const char*g_items_en[NITEMS][6]={
{"CPU PERFORMANCE","CPU in performance mode, within the current limit.","Helps games limited by CPU.","Does not help GPU, SD or RAM.","0-15%. Zero if already at the limit.",""},
{"UNLOCK CPU MAX","Unlocks the highest CPU step in the table.","Helps when the system limits the CPU.","Does not create a new frequency.","0-17% clock. FPS may rise less.","More heat and battery use. May freeze."},
{"GPU PERFORMANCE","GPU in performance mode, within the current limit.","Helps games limited by GPU.","Does not help CPU, SD or RAM.","0-15%. Zero if already at the limit.",""},
{"UNLOCK GPU MAX","Unlocks the highest GPU step in the table.","Helps a GPU limited by the system.","Does not create a new frequency.","E.g. 520 to 600 MHz = +15% clock.","More heat and battery use. May freeze."},
{"GPU LOCKED AT MAX","Holds the GPU at the current limit.","Prevents drops when the GPU lowers its clock.","Does not pass the current limit.","0-10%, with fewer stutters.","More heat and battery use all the time."},
{"MEMORY/ZRAM + CACHE","Adjusts RAM, zram and cache.","Helps when RAM is tight.","Does not create RAM or close games.","0-5%, more in stutter than FPS.",""},
{"SD/IO + WRITEBACK","Adjusts card reading and writing.","Helps loading and file reading.","Does not fix a slow card.","0-5%. Loading may improve more.",""},
{"GAME MODE (SERVICES)","Stops Samba and filebrowser if active.","Frees CPU, RAM and network.","Does nothing if already stopped.","0-5%.",""},
{"GAME MODE EXTRA","Stops torrent, media and Docker through the system. Does not touch Syncthing.","Frees CPU, RAM, SD and network.","Does nothing if no service is active.","0-5%.","Downloads and media stop until restore."},
{"AIRPLANE MODE (NET/BT)","Turns off Wi-Fi and Bluetooth.","Keeps network out of the game.","Does not speed up CPU or GPU.","0-3%. Usually zero.","No network or Bluetooth controller until restore."},
{"BRIGHTNESS SAVER","Lowers brightness to about 60%.","Saves battery and reduces heat.","Does not change FPS.","0% FPS.","Darker screen until restore."},
{"SHADER/TEMP CACHE","Deletes shader cache that can be rebuilt.","Frees space and removes old cache.","Does not delete saves, configs or ROMs.","0% FPS.","Shaders rebuild on next launch."},
{"EXTRA ZRAM + IDLE","Tries to make zram faster. Does not resize it.","Helps when RAM is tight.","Does not create RAM.","0-5% when RAM is tight.","The system may refuse while zram is in use."},
{"TEMPERATURE MONITOR","Shows temperature. Changes no limit.","Shows if heat is holding the game back.","Does not cool the device.","0% FPS.","Read only. Changes nothing."},
{"PRIORITY/AFFINITY","Gives priority to the game already open.","Helps when another process fights for CPU.","Does nothing without a known game open.","0-5% under CPU contention.","The rest of the system may slow down."},
{"LIVE MONITOR","Writes temperature, clocks, RAM and services to the report.","Helps find the bottleneck.","Changes no setting.","0% FPS.",""},
{"BOOST CONFIG BACKUP","Saves app state, buttons, music and volume.","Useful before changing cards or testing.","Does not save games or saves.","0% FPS.",""},
{"RESTORE BACKUP","Restores the saved app backup.","Recovers app settings.","Does not turn settings on by itself.","0% FPS.",""},
{"MENU MUSIC","Turns menu music on or off.","Menu comfort only.","Does not change performance.","0% FPS.",""},
{"MUSIC VOLUME","Adjusts volume from 0% to 100%. Starts at 50%.","Sets music to the right volume.","Does not change performance.","0% FPS.",""},
{"TURN OFF BOOSTER (RESTORE ALL)","Turns off every setting and restores the originals.","Clears the boost without going item by item.","Does not delete backup, log, music or volume.","0%. Back to normal performance.",""},
{"DEVICE STATUS","Shows CPU, GPU, RAM, SD, temperature and services.","Checks the current state.","Changes nothing.","0% FPS.",""},
{"OVERCLOCK (BLOCKED)","Blocked. Does not pass the system table.","Nothing, because it is not applied.","Not applied in this app.","0% applied.","High risk of heat and freezes."},
{"VOLTAGE (BLOCKED)","Blocked. Does not change voltage.","Nothing, because it is not applied.","Not applied in this app.","0% applied.","Can damage the device."},
{"DTB/KERNEL (BLOCKED)","Blocked. Does not change DTB, kernel or boot.","Nothing, because it is not applied.","Not applied in this app.","0% applied.","The device may not boot."},
{"EXIT","Closes the app. Active settings stay on.","Back to the menu to play with boost.","Turns nothing off.","0% FPS.",""},
{"AUTO RAM (BACKGROUND)","Manages RAM in the background, only under pressure.","Prevents stutter in heavy games.","Does not create RAM or close processes.","0-5% stability. FPS may not change.",""},
{"DISPLAY/SOUND/CTRL RESPONSE","Adjusts vsync, sound and controller where allowed.","May reduce display, sound and input delay.","Does not raise FPS.","0% FPS.",""},
{"CPU NO SLEEP","Stops the CPU from deep sleep.","Avoids wake-up delay during games.","Does not pass the clock limit.","0-3%, more in stutter than FPS.","More battery use and heat."},
{"IRQ ON RIGHT CORES","Moves SD, network and USB interrupts off the main core.","Avoids reading and network stutter.","Does not speed up CPU or GPU.","0-3% in stutter.","May not help devices with few cores."},
{"GLOBAL PROFILE","Applies priority when a known game opens.","No need to open Booster during a game.","Does not help unknown processes.","0-5% under CPU contention.","The rest of the system may slow down."},
{"MENU ANIMATION","Turns the animated background on or off.","Simpler, lighter menu.","Does not change in-game FPS.","0% FPS.",""},
{"LIGHT MODE","Turns on the safe set: CPU, GPU, RAM, SD, response and game mode.","Good starting point.","Does not unlock limits or medium/danger items.","0-8%. Zero if already at the limit.",""},
{"MEDIUM MODE","Light mode plus global profile, IRQ and extra game mode.","More stability than light mode.","Does not unlock CPU or GPU MAX.","0-10%. May be zero.","Stays on after exit. Test in game."},
{"HEAVY MODE","Medium mode plus CPU/GPU MAX and locked GPU.","Uses the table limit.","Does not pass the table.","0-20%. May be zero.","Heat, battery use and possible freezes."},
{"LIGHT GLOBAL EXTRAS","Turns off LED and vibration where allowed.","Less drain and distraction.","Does not speed up CPU or GPU.","0-1%.",""},
{"SMALLER AUDIO BUFFER","Lowers the audio buffer where allowed.","May reduce sound delay.","Does not raise FPS.","0% FPS.","Sound may crackle or cut out."},
{"MANUAL SD FSTRIM","Runs fstrim on the card if available.","May keep SD writes more stable.","Does not format or delete files.","0-3% in writes and loading.","Use with good battery and no transfers."},
{"GLOBAL SD/RAM TEST","Checks RAM, temperature and SD. Read only.","Helps find the bottleneck.","Changes no setting.","0% direct.",""},
{"DIABLO MODE","Turns on heavy mode and extras, one item at a time. Stops on critical failure or excess heat.","Gets what is left from the device.","Does not pass the table or become another console.","0-25% in the test scene. May be zero.","Heat, battery use and possible freezes. Test carefully."},
{"LIGHT FPS TEST","Measures before, turns on light mode, measures again.","Shows light mode gain in this scene.","Does not measure a specific game.","Usually 0-8%.",""},
{"MEDIUM FPS TEST","Measures before, turns on medium mode, measures again.","Shows medium mode gain in this scene.","Does not measure a specific game.","Usually 0-10%.","More heat and battery use than light mode."},
{"HEAVY FPS TEST","Measures before, turns on heavy mode, measures again.","Shows heavy mode gain in this scene.","Does not measure a specific game.","Usually 0-20%.","Heat, battery use and possible freezes."},
{"DIABLO FPS TEST","Measures before, turns on diablo mode, measures again.","Shows the app limit in this scene.","Does not measure a specific game.","Usually 0-25%. May be zero.","Heat, battery use and possible freezes."},
{"LANGUAGE / IDIOMA","Changes the app language.","Portuguese, English, Spanish and Russian.","Does not change performance.","0% FPS.",""},
{"SIMPLE/ADVANCED INTERFACE","Chooses simple screen or full menus.","Simple only shows modes. Advanced shows everything.","Does not change performance.","0% FPS.",""},
};
static const char*g_items_es[NITEMS][6]={
{"CPU PERFORMANCE","CPU en rendimiento, sin pasar el límite actual.","Ayuda juegos limitados por CPU.","No ayuda GPU, SD ni RAM.","0-15%. Cero si ya estaba en el límite.",""},
{"DESBLOQUEAR CPU MAX","Libera el paso más alto de CPU de la tabla.","Ayuda cuando el sistema limita la CPU.","No crea una frecuencia nueva.","0-17% de reloj. El FPS puede subir menos.","Más calor y batería. Puede trabarse."},
{"GPU PERFORMANCE","GPU en rendimiento, sin pasar el límite actual.","Ayuda juegos limitados por GPU.","No ayuda CPU, SD ni RAM.","0-15%. Cero si ya estaba en el límite.",""},
{"DESBLOQUEAR GPU MAX","Libera el paso más alto de GPU de la tabla.","Ayuda una GPU limitada por el sistema.","No crea una frecuencia nueva.","Ej.: 520 a 600 MHz = +15% de reloj.","Más calor y batería. Puede trabarse."},
{"GPU FIJA EN MAX","Mantiene la GPU en el límite actual.","Evita caídas cuando la GPU baja el reloj.","No pasa el límite actual.","0-10%, con menos tirones.","Más calor y batería todo el tiempo."},
{"MEMORIA/ZRAM + CACHE","Ajusta RAM, zram y caché.","Ayuda cuando la RAM aprieta.","No crea RAM ni cierra juegos.","0-5%, más en tirones que en FPS.",""},
{"SD/IO + WRITEBACK","Ajusta lectura y escritura de la tarjeta.","Ayuda cargas y lectura de archivos.","No arregla una tarjeta lenta.","0-5%. La carga puede mejorar más.",""},
{"MODO JUEGO (SERVICIOS)","Detiene Samba y filebrowser si están activos.","Libera CPU, RAM y red.","No hace nada si ya estaban detenidos.","0-5%.",""},
{"MODO JUEGO EXTRA","Detiene torrent, media y Docker por el sistema. No toca Syncthing.","Libera CPU, RAM, SD y red.","No hace nada si ningún servicio está activo.","0-5%.","Descargas y media paran hasta restaurar."},
{"MODO AVION (RED/BT)","Apaga Wi-Fi y Bluetooth.","Quita la red del camino del juego.","No acelera CPU ni GPU.","0-3%. Casi siempre cero.","Sin red ni mando Bluetooth hasta restaurar."},
{"BRILLO AHORRO","Baja el brillo a cerca del 60%.","Ahorra batería y calienta menos.","No cambia el FPS.","0% de FPS.","Pantalla más oscura hasta restaurar."},
{"CACHE SHADER/TEMP","Borra caché de shaders que puede rehacerse.","Libera espacio y quita caché vieja.","No borra partidas, configs ni ROMs.","0% de FPS.","Los shaders se rehacen al abrir."},
{"ZRAM EXTRA + IDLE","Intenta hacer la zram más rápida. No cambia su tamaño.","Ayuda con RAM apretada.","No crea RAM.","0-5% con RAM apretada.","El sistema puede negarse con zram en uso."},
{"MONITOR TEMPERATURA","Muestra la temperatura. No cambia límites.","Ayuda a saber si el calor frena el juego.","No enfría el aparato.","0% de FPS.","Solo lectura. No altera el sistema."},
{"PRIORIDAD/AFINIDAD","Da prioridad al juego ya abierto.","Ayuda si otro proceso disputa la CPU.","No hace nada sin juego conocido abierto.","0-5% con disputa de CPU.","El resto del sistema puede ir lento."},
{"MONITOR EN VIVO","Guarda temperatura, relojes, RAM y servicios en el informe.","Ayuda a hallar el cuello de botella.","No cambia ningún ajuste.","0% de FPS.",""},
{"BACKUP CONFIG BOOST","Guarda estado, botones, música y volumen.","Sirve antes de cambiar tarjeta o probar.","No guarda juegos ni partidas.","0% de FPS.",""},
{"RESTAURAR BACKUP","Vuelve la copia guardada del app.","Recupera la configuración del app.","No activa ajustes solo.","0% de FPS.",""},
{"MUSICA DEL MENU","Enciende o apaga la música del menú.","Solo comodidad en el menú.","No cambia el rendimiento.","0% de FPS.",""},
{"VOLUMEN DE LA MUSICA","Ajusta el volumen de 0% a 100%. Empieza en 50%.","Deja la música en el volumen justo.","No cambia el rendimiento.","0% de FPS.",""},
{"APAGAR BOOSTER (RESTAURAR TODO)","Apaga todos los ajustes y vuelve al original.","Limpia el boost sin ir ítem por ítem.","No borra backup, log, música ni volumen.","0%. Vuelve al rendimiento normal.",""},
{"ESTADO DEL APARATO","Muestra CPU, GPU, RAM, SD, temperatura y servicios.","Sirve para revisar el estado actual.","No cambia nada.","0% de FPS.",""},
{"OVERCLOCK (BLOQUEADO)","Bloqueado. No pasa la tabla del sistema.","Nada, porque no se aplica.","No se aplica en este app.","0% aplicado.","Riesgo alto de calor y trabas."},
{"VOLTAJE (BLOQUEADO)","Bloqueado. No toca el voltaje.","Nada, porque no se aplica.","No se aplica en este app.","0% aplicado.","Puede dañar el aparato."},
{"DTB/KERNEL (BLOQUEADO)","Bloqueado. No cambia DTB, kernel ni boot.","Nada, porque no se aplica.","No se aplica en este app.","0% aplicado.","El aparato puede no encender."},
{"SALIR","Cierra el app. Lo activo sigue activo.","Vuelve al menú para jugar con boost.","No apaga ningún ajuste.","0% de FPS.",""},
{"RAM AUTOMATICA (FONDO)","Cuida la RAM en segundo plano, solo bajo presión.","Evita tirones en juego pesado.","No crea RAM ni cierra procesos.","0-5% de estabilidad. El FPS puede no cambiar.",""},
{"RESPUESTA PANTALLA/SONIDO/CTRL","Ajusta vsync, sonido y mando donde el sistema permite.","Puede bajar el atraso de pantalla, sonido y mando.","No sube el FPS.","0% de FPS.",""},
{"CPU SIN DORMIR","Impide que la CPU entre en descanso profundo.","Evita atraso al despertar en el juego.","No pasa el límite de reloj.","0-3%, más en tirones que en FPS.","Gasta más batería y calienta más."},
{"IRQ EN NUCLEOS CORRECTOS","Quita interrupciones de SD, red y USB del núcleo principal.","Evita tirones de lectura y red.","No acelera CPU ni GPU.","0-3% en tirones.","Puede no ayudar con pocos núcleos."},
{"PERFIL GLOBAL","Aplica prioridad cuando abre un juego conocido.","Evita abrir Booster con el juego abierto.","No ayuda procesos desconocidos.","0-5% con disputa de CPU.","El resto del sistema puede ir lento."},
{"ANIMACION DEL MENU","Enciende o apaga el fondo animado.","Menú más simple y liviano.","No cambia el FPS en el juego.","0% de FPS.",""},
{"MODO LIGERO","Enciende el conjunto seguro: CPU, GPU, RAM, SD, respuesta y modo juego.","Buen punto de partida.","No libera límites ni ítems medios/peligrosos.","0-8%. Cero si ya estaba en el límite.",""},
{"MODO MEDIO","Modo ligero, perfil global, IRQ y modo juego extra.","Más estabilidad que el ligero.","No libera CPU ni GPU MAX.","0-10%. Puede ser cero.","Queda activo al salir. Prueba en el juego."},
{"MODO PESADO","Modo medio, CPU/GPU MAX y GPU fija.","Usa el límite de la tabla.","No pasa la tabla.","0-20%. Puede ser cero.","Calienta, gasta batería y puede trabarse."},
{"EXTRAS LIGEROS GLOBALES","Apaga LED y vibración donde el sistema permite.","Menos gasto y distracción.","No acelera CPU ni GPU.","0-1%.",""},
{"BUFFER DE AUDIO MENOR","Reduce el buffer de audio donde el sistema permite.","Puede bajar el atraso del sonido.","No sube el FPS.","0% de FPS.","El sonido puede crujir o cortarse."},
{"FSTRIM MANUAL SD","Corre fstrim en la tarjeta si el sistema lo tiene.","Puede mantener la escritura SD más estable.","No formatea ni borra archivos.","0-3% en escritura y carga.","Usa buena batería y sin transferencias."},
{"PRUEBA SD/RAM GLOBAL","Revisa RAM, temperatura y SD. Solo lectura.","Ayuda a hallar el cuello de botella.","No cambia ningún ajuste.","0% directo.",""},
{"MODO DIABLO","Enciende el pesado y extras, un ítem por vez. Para si algo crítico falla o calienta demasiado.","Saca lo que aún se puede del aparato.","No pasa la tabla ni se vuelve otra consola.","0-25% en la escena de prueba. Puede ser cero.","Calienta, gasta batería y puede trabarse. Prueba con cuidado."},
{"PRUEBA FPS LIGERO","Mide antes, enciende el modo ligero y mide otra vez.","Muestra la ganancia del ligero en esta escena.","No mide un juego específico.","Normalmente 0-8%.",""},
{"PRUEBA FPS MEDIO","Mide antes, enciende el modo medio y mide otra vez.","Muestra la ganancia del medio en esta escena.","No mide un juego específico.","Normalmente 0-10%.","Calienta y gasta más que el ligero."},
{"PRUEBA FPS PESADO","Mide antes, enciende el modo pesado y mide otra vez.","Muestra la ganancia del pesado en esta escena.","No mide un juego específico.","Normalmente 0-20%.","Calienta, gasta batería y puede trabarse."},
{"PRUEBA FPS DIABLO","Mide antes, enciende el modo diablo y mide otra vez.","Muestra el límite del app en esta escena.","No mide un juego específico.","Normalmente 0-25%. Puede ser cero.","Calienta, gasta batería y puede trabarse."},
{"IDIOMA / LANGUAGE","Cambia el idioma del app.","Portugués, inglés, español y ruso.","No cambia el rendimiento.","0% de FPS.",""},
{"INTERFAZ SIMPLE/AVANZADA","Elige pantalla simple o menus completos.","Simple solo muestra modos. Avanzada muestra todo.","No cambia el rendimiento.","0% de FPS.",""},
};
static const char*g_items_ru[NITEMS][6]={
{"ПРОИЗВОДИТЕЛЬНОСТЬ CPU","CPU в режиме performance, в пределах текущего лимита.","Помогает играм, упирающимся в CPU.","Не помогает GPU, SD или RAM.","0-15%. Ноль, если уже на лимите.",""},
{"РАЗБЛОКИРОВАТЬ CPU MAX","Открывает самую высокую ступень CPU из таблицы.","Помогает, когда система ограничивает CPU.","Не создаёт новую частоту.","0-17% частоты. FPS может вырасти меньше.","Больше нагрев и расход батареи. Может зависнуть."},
{"ПРОИЗВОДИТЕЛЬНОСТЬ GPU","GPU в режиме performance, в пределах текущего лимита.","Помогает играм, упирающимся в GPU.","Не помогает CPU, SD или RAM.","0-15%. Ноль, если уже на лимите.",""},
{"РАЗБЛОКИРОВАТЬ GPU MAX","Открывает самую высокую ступень GPU из таблицы.","Помогает GPU, ограниченной системой.","Не создаёт новую частоту.","Напр. 520 до 600 МГц = +15% частоты.","Больше нагрев и расход батареи. Может зависнуть."},
{"GPU НА МАКСИМУМЕ","Держит GPU на текущем лимите.","Убирает падения при снижении частоты GPU.","Не превышает текущий лимит.","0-10%, меньше рывков.","Нагрев и расход батареи всё время."},
{"ПАМЯТЬ/ZRAM + КЭШ","Настраивает RAM, zram и кэш.","Помогает, когда RAM мало.","Не создаёт RAM и не закрывает игры.","0-5%, больше от рывков, чем FPS.",""},
{"SD/IO + WRITEBACK","Настраивает чтение и запись карты.","Помогает загрузке и чтению файлов.","Не чинит медленную карту.","0-5%. Загрузка может улучшиться больше.",""},
{"ИГРОВОЙ РЕЖИМ (СЛУЖБЫ)","Останавливает Samba и filebrowser, если активны.","Освобождает CPU, RAM и сеть.","Ничего не делает, если уже остановлены.","0-5%.",""},
{"ИГРОВОЙ РЕЖИМ ПЛЮС","Останавливает торрент, медиа и Docker через систему. Syncthing не трогает.","Освобождает CPU, RAM, SD и сеть.","Ничего не делает без активных служб.","0-5%.","Загрузки и медиа остановятся до восстановления."},
{"АВИАРЕЖИМ (СЕТЬ/BT)","Выключает Wi-Fi и Bluetooth.","Убирает сеть с пути игры.","Не ускоряет CPU или GPU.","0-3%. Обычно ноль.","Без сети и Bluetooth-геймпада до восстановления."},
{"ЭКОНОМИЯ ЯРКОСТИ","Снижает яркость примерно до 60%.","Экономит батарею и снижает нагрев.","Не меняет FPS.","0% FPS.","Экран темнее до восстановления."},
{"КЭШ ШЕЙДЕРОВ/TEMP","Удаляет кэш шейдеров, который можно пересоздать.","Освобождает место и убирает старый кэш.","Не удаляет сохранения, конфиги и ROM.","0% FPS.","Шейдеры пересоздадутся при запуске."},
{"ZRAM ПЛЮС + IDLE","Пытается ускорить zram. Размер не меняет.","Помогает при нехватке RAM.","Не создаёт RAM.","0-5% при нехватке RAM.","Система может отказать при активной zram."},
{"МОНИТОР ТЕМПЕРАТУРЫ","Показывает температуру. Лимиты не меняет.","Показывает, мешает ли нагрев игре.","Не охлаждает устройство.","0% FPS.","Только чтение. Ничего не меняет."},
{"ПРИОРИТЕТ/АФФИНИТЕТ","Даёт приоритет уже открытой игре.","Помогает, когда другой процесс спорит за CPU.","Ничего не делает без известной игры.","0-5% при споре за CPU.","Остальная система может замедлиться."},
{"ЖИВОЙ МОНИТОР","Пишет температуру, частоты, RAM и службы в отчёт.","Помогает найти узкое место.","Не меняет настройки.","0% FPS.",""},
{"РЕЗЕРВ КОНФИГА BOOST","Сохраняет состояние, кнопки, музыку и громкость.","Полезно перед сменой карты или тестом.","Не сохраняет игры и сохранения.","0% FPS.",""},
{"ВОССТАНОВИТЬ РЕЗЕРВ","Возвращает сохранённый резерв приложения.","Восстанавливает настройки приложения.","Сам настройки не включает.","0% FPS.",""},
{"МУЗЫКА МЕНЮ","Включает или выключает музыку меню.","Только удобство в меню.","Не меняет производительность.","0% FPS.",""},
{"ГРОМКОСТЬ МУЗЫКИ","Громкость от 0% до 100%. Старт с 50%.","Ставит нужную громкость музыки.","Не меняет производительность.","0% FPS.",""},
{"ВЫКЛЮЧИТЬ BOOSTER (ВСЁ НАЗАД)","Выключает все настройки и возвращает оригинал.","Чистит boost без прохода по пунктам.","Не удаляет резерв, лог, музыку и громкость.","0%. Обычная производительность.",""},
{"СТАТУС УСТРОЙСТВА","Показывает CPU, GPU, RAM, SD, температуру и службы.","Проверяет текущее состояние.","Ничего не меняет.","0% FPS.",""},
{"РАЗГОН (ЗАБЛОКИРОВАН)","Заблокирован. Не превышает таблицу системы.","Ничего, потому что не применяется.","В этом приложении не применяется.","0% применено.","Высокий риск нагрева и зависаний."},
{"НАПРЯЖЕНИЕ (ЗАБЛОКИРОВАНО)","Заблокировано. Напряжение не трогает.","Ничего, потому что не применяется.","В этом приложении не применяется.","0% применено.","Может повредить устройство."},
{"DTB/KERNEL (ЗАБЛОКИРОВАНО)","Заблокировано. DTB, kernel и boot не меняет.","Ничего, потому что не применяется.","В этом приложении не применяется.","0% применено.","Устройство может не включиться."},
{"ВЫХОД","Закрывает приложение. Активное остаётся активным.","Назад в меню играть с boost.","Ничего не выключает.","0% FPS.",""},
{"АВТО RAM (ФОН)","Следит за RAM в фоне, только под давлением.","Убирает рывки в тяжёлых играх.","Не создаёт RAM и не закрывает процессы.","0-5% стабильности. FPS может не измениться.",""},
{"ОТКЛИК ЭКРАН/ЗВУК/CTRL","Настраивает vsync, звук и геймпад, где разрешено.","Может снизить задержку экрана, звука и ввода.","Не повышает FPS.","0% FPS.",""},
{"CPU БЕЗ СНА","Не даёт CPU уходить в глубокий сон.","Убирает задержку пробуждения в игре.","Не превышает лимит частоты.","0-3%, больше от рывков, чем FPS.","Больше расход батареи и нагрев."},
{"IRQ НА НУЖНЫХ ЯДРАХ","Убирает прерывания SD, сети и USB с главного ядра.","Убирает рывки чтения и сети.","Не ускоряет CPU или GPU.","0-3% от рывков.","Может не помочь при малом числе ядер."},
{"ГЛОБАЛЬНЫЙ ПРОФИЛЬ","Ставит приоритет при открытии известной игры.","Не нужно открывать Booster во время игры.","Не помогает неизвестным процессам.","0-5% при споре за CPU.","Остальная система может замедлиться."},
{"АНИМАЦИЯ МЕНЮ","Включает или выключает анимированный фон.","Меню проще и легче.","Не меняет FPS в игре.","0% FPS.",""},
{"ЛЁГКИЙ РЕЖИМ","Включает безопасный набор: CPU, GPU, RAM, SD, отклик и игровой режим.","Хорошая стартовая точка.","Не открывает лимиты и средние/опасные пункты.","0-8%. Ноль, если уже на лимите.",""},
{"СРЕДНИЙ РЕЖИМ","Лёгкий режим, глобальный профиль, IRQ и игровой режим плюс.","Стабильнее лёгкого режима.","Не открывает CPU или GPU MAX.","0-10%. Может быть ноль.","Остаётся включён после выхода. Проверь в игре."},
{"ТЯЖЁЛЫЙ РЕЖИМ","Средний режим, CPU/GPU MAX и GPU на максимуме.","Использует лимит таблицы.","Не превышает таблицу.","0-20%. Может быть ноль.","Нагрев, расход батареи и возможные зависания."},
{"ЛЁГКИЕ ГЛОБАЛЬНЫЕ ЭКСТРЫ","Выключает LED и вибрацию, где разрешено.","Меньше расход и отвлечений.","Не ускоряет CPU или GPU.","0-1%.",""},
{"МЕНЬШЕ АУДИОБУФЕР","Снижает аудиобуфер, где разрешено.","Может снизить задержку звука.","Не повышает FPS.","0% FPS.","Звук может трещать или прерываться."},
{"РУЧНОЙ FSTRIM SD","Запускает fstrim карты, если доступен.","Может держать запись SD стабильнее.","Не форматирует и не удаляет файлы.","0-3% в записи и загрузке.","Хорошая батарея и без передач."},
{"ГЛОБАЛЬНЫЙ ТЕСТ SD/RAM","Проверяет RAM, температуру и SD. Только чтение.","Помогает найти узкое место.","Не меняет настройки.","0% напрямую.",""},
{"РЕЖИМ DIABLO","Включает тяжёлый режим и экстры по одному. Стоп при критической ошибке или перегреве.","Выжимает остаток устройства.","Не превышает таблицу и не становится другой консолью.","0-25% в тестовой сцене. Может быть ноль.","Нагрев, расход батареи и возможные зависания. Тестируй осторожно."},
{"ТЕСТ FPS ЛЁГКИЙ","Замер до, лёгкий режим, замер снова.","Показывает прирост лёгкого режима в сцене.","Не измеряет конкретную игру.","Обычно 0-8%.",""},
{"ТЕСТ FPS СРЕДНИЙ","Замер до, средний режим, замер снова.","Показывает прирост среднего режима в сцене.","Не измеряет конкретную игру.","Обычно 0-10%.","Нагрев и расход больше лёгкого."},
{"ТЕСТ FPS ТЯЖЁЛЫЙ","Замер до, тяжёлый режим, замер снова.","Показывает прирост тяжёлого режима в сцене.","Не измеряет конкретную игру.","Обычно 0-20%.","Нагрев, расход батареи и возможные зависания."},
{"ТЕСТ FPS DIABLO","Замер до, режим diablo, замер снова.","Показывает предел приложения в сцене.","Не измеряет конкретную игру.","Обычно 0-25%. Может быть ноль.","Нагрев, расход батареи и возможные зависания."},
{"ЯЗЫК / LANGUAGE","Меняет язык приложения.","Португальский, английский, испанский и русский.","Не меняет производительность.","0% FPS.",""},
{"ПРОСТОЙ/РАСШИРЕННЫЙ ИНТЕРФЕЙС","Выбирает простой экран или полные меню.","Простой показывает только режимы. Расширенный показывает всё.","Не меняет производительность.","0% FPS.",""},
};

static const char*item_field(int idx,int field){
 if(g_lang==LANG_EN)return g_items_en[idx][field];
 if(g_lang==LANG_ES)return g_items_es[idx][field];
 if(g_lang==LANG_RU)return g_items_ru[idx][field];
 return field==0?g_items[idx].name:field==1?g_items[idx].does:field==2?g_items[idx].better:
        field==3?g_items[idx].notbetter:field==4?g_items[idx].gain:g_items[idx].risk;
}
static const char*item_name(int idx){return item_field(idx,0);}

enum{AREA_SEGURA,AREA_MEDIA,AREA_PERIGOSA,AREA_DIABLO,AREA_CONFIG,NPAGES};
typedef struct{int idx;int page;} menu_entry_t;
#define ME(i,p) {i,p}
static const menu_entry_t g_menu[]={
 ME(IT_MODOLEVE,AREA_SEGURA),ME(IT_CPU,AREA_SEGURA),ME(IT_GPU,AREA_SEGURA),ME(IT_MEM,AREA_SEGURA),ME(IT_RAMAUTO,AREA_SEGURA),ME(IT_IO,AREA_SEGURA),ME(IT_RESPOSTA,AREA_SEGURA),ME(IT_EXTRAS,AREA_SEGURA),ME(IT_JOGO,AREA_SEGURA),ME(IT_TESTESD,AREA_SEGURA),ME(IT_FPSLEVE,AREA_SEGURA),
 ME(IT_MODOMEDIO,AREA_MEDIA),ME(IT_PERFIL,AREA_MEDIA),ME(IT_PRIO,AREA_MEDIA),ME(IT_CPUNODORME,AREA_MEDIA),ME(IT_IRQ,AREA_MEDIA),ME(IT_AUDIOBUF,AREA_MEDIA),ME(IT_FSTRIM,AREA_MEDIA),ME(IT_JOGOEXTRA,AREA_MEDIA),ME(IT_REDE,AREA_MEDIA),ME(IT_BRILHO,AREA_MEDIA),ME(IT_LIMPAR,AREA_MEDIA),ME(IT_ZRAMEXTRA,AREA_MEDIA),ME(IT_TEMP,AREA_MEDIA),ME(IT_FPSMEDIO,AREA_MEDIA),
 ME(IT_MODOPESADO,AREA_PERIGOSA),ME(IT_CPUMAX,AREA_PERIGOSA),ME(IT_GPUMAX,AREA_PERIGOSA),ME(IT_GPULOCK,AREA_PERIGOSA),ME(IT_FPSPESADO,AREA_PERIGOSA),ME(IT_OC,AREA_PERIGOSA),ME(IT_VOLT,AREA_PERIGOSA),ME(IT_DTB,AREA_PERIGOSA),
 ME(IT_MODODIABLO,AREA_DIABLO),ME(IT_FPSDIABLO,AREA_DIABLO),ME(IT_CPUMAX,AREA_DIABLO),ME(IT_GPUMAX,AREA_DIABLO),ME(IT_GPULOCK,AREA_DIABLO),ME(IT_CPUNODORME,AREA_DIABLO),ME(IT_IRQ,AREA_DIABLO),ME(IT_PERFIL,AREA_DIABLO),ME(IT_AUDIOBUF,AREA_DIABLO),ME(IT_REDE,AREA_DIABLO),ME(IT_EXTRAS,AREA_DIABLO),ME(IT_LIMPAR,AREA_DIABLO),ME(IT_FSTRIM,AREA_DIABLO),
 ME(IT_IDIOMA,AREA_CONFIG),ME(IT_INTERFACE,AREA_CONFIG),ME(IT_MUSICA,AREA_CONFIG),ME(IT_VOLUME,AREA_CONFIG),ME(IT_ANIMACAO,AREA_CONFIG),ME(IT_RESTAURAR,AREA_CONFIG),ME(IT_STATUS,AREA_CONFIG),ME(IT_MONITOR,AREA_CONFIG),ME(IT_BACKUP,AREA_CONFIG),ME(IT_BACKUPR,AREA_CONFIG),ME(IT_SAIR,AREA_CONFIG)};
#define NMENU ((int)(sizeof(g_menu)/sizeof(g_menu[0])))
static int g_page=AREA_SEGURA,g_page_from=AREA_SEGURA,g_cube_dir=1;
static double g_cube_start=-10;
static int g_page_sel[NPAGES]={IT_MODOLEVE,IT_MODOMEDIO,IT_MODOPESADO,IT_MODODIABLO,IT_MUSICA};
static int g_page_top[NPAGES]={0,0,0,0,0};
static int area_of(int idx){
 switch(idx){
  case IT_MODODIABLO:case IT_FPSDIABLO:return AREA_DIABLO;
  case IT_JOGOEXTRA:case IT_REDE:case IT_BRILHO:case IT_LIMPAR:
  case IT_ZRAMEXTRA:case IT_PRIO:case IT_TEMP:case IT_CPUNODORME:
  case IT_IRQ:case IT_PERFIL:case IT_MODOMEDIO:case IT_AUDIOBUF:case IT_FSTRIM:case IT_FPSMEDIO:return AREA_MEDIA;
  case IT_CPUMAX:case IT_GPUMAX:case IT_GPULOCK:
  case IT_OC:case IT_VOLT:case IT_DTB:case IT_MODOPESADO:case IT_FPSPESADO:return AREA_PERIGOSA;
  case IT_MUSICA:case IT_VOLUME:case IT_STATUS:case IT_MONITOR:
  case IT_BACKUP:case IT_BACKUPR:case IT_SAIR:case IT_ANIMACAO:case IT_IDIOMA:case IT_INTERFACE:return AREA_CONFIG;
  default:return AREA_SEGURA;
 }
}
static const char*area_name(int area){
 if(area==AREA_SEGURA)return T("AREA SEGURA","SAFE AREA","AREA SEGURA","БЕЗОПАСНАЯ ЗОНА");
 if(area==AREA_MEDIA)return T("AREA MEDIA / ATENCAO","MEDIUM AREA / CAUTION","AREA MEDIA / ATENCION","СРЕДНЯЯ ЗОНА / ВНИМАНИЕ");
 if(area==AREA_PERIGOSA)return T("AREA PERIGOSA","DANGER AREA","AREA PELIGROSA","ОПАСНАЯ ЗОНА");
 if(area==AREA_DIABLO)return T("AREA DIABLO","DIABLO AREA","AREA DIABLO","ЗОНА DIABLO");
 return T("CONFIGURACAO DO APP","APP SETTINGS","CONFIGURACION DEL APP","НАСТРОЙКИ ПРИЛОЖЕНИЯ");
}
static void area_color(int area,float*r,float*g,float*b){
 if(area==AREA_SEGURA){*r=0.35f;*g=0.95f;*b=0.5f;}
 else if(area==AREA_MEDIA){*r=1;*g=0.78f;*b=0.3f;}
 else if(area==AREA_PERIGOSA){*r=1;*g=0.42f;*b=0.38f;}
 else if(area==AREA_DIABLO){*r=1;*g=0.12f;*b=0.1f;}
 else{*r=0.45f;*g=0.8f;*b=1;}
}
static int page_count(int page){int n=0;for(int i=0;i<NMENU;i++)if(g_menu[i].page==page)n++;return n;}
static int page_item(int page,int pos){int n=0;for(int i=0;i<NMENU;i++)if(g_menu[i].page==page){if(n==pos)return g_menu[i].idx;n++;}return g_menu[0].idx;}
static int page_pos_of(int page,int idx){int n=0;for(int i=0;i<NMENU;i++)if(g_menu[i].page==page){if(g_menu[i].idx==idx)return n;n++;}return 0;}
static void menu_move(int dir){
 int n=page_count(g_page);
 int pos=(page_pos_of(g_page,g_sel)+dir+n)%n;
 g_sel=page_item(g_page,pos);
 g_page_sel[g_page]=g_sel;
}
static double cube_now(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec/1e9;}
static void page_move(int dir){
 if(cube_now()-g_cube_start<0.45)return;
 g_page_sel[g_page]=g_sel;
 g_page_from=g_page;
 g_cube_dir=dir>0?1:-1;
 g_page=(g_page+g_cube_dir+NPAGES)%NPAGES;
 g_sel=g_page_sel[g_page];
 g_cube_start=cube_now();
}
#define MENU_ROWS (NMENU+NPAGES)
static int menu_row(int row,int*area_out){
 int r=0;
 for(int area=0;area<NPAGES;area++){
  if(row==r){if(area_out)*area_out=area;return -1;}
  r++;
  for(int i=0;i<NMENU;i++)if(g_menu[i].page==area){
   if(row==r){if(area_out)*area_out=area;return g_menu[i].idx;}
   r++;
  }
 }
 if(area_out)*area_out=AREA_SEGURA;
 return -1;
}

static void logmsg(const char*s){
 char line[2600];struct timespec ts;clock_gettime(CLOCK_REALTIME,&ts);
 struct tm tmv;localtime_r(&ts.tv_sec,&tmv);char when[32];
 strftime(when,sizeof when,"%H:%M:%S",&tmv);
 int len=snprintf(line,sizeof line,"[%s] %s\n",when,s);
 if(len>0){
  if(g_log_fd>=0){ssize_t w=write(g_log_fd,line,(size_t)len);(void)w;fsync(g_log_fd);}
  ssize_t w=write(STDOUT_FILENO,line,(size_t)len);(void)w;
 }
}
static void smart_already(const char*what){
 g_smart_already++;
 char m[900];snprintf(m,sizeof m,"[inteligencia] ja otimizado: %s; nao reaplicado por cima",what);logmsg(m);
 size_t used=strlen(g_smart_note);
 if(used+2<sizeof g_smart_note)snprintf(g_smart_note+used,sizeof g_smart_note-used,"%s%s",used?"; ":"",what);
}
static void log_signal(int sig){
 static const char pre[]="SINAL recebido: ";
 char num[4];int n=0,v=sig;
 if(v>=10)num[n++]=(char)('0'+v/10);
 num[n++]=(char)('0'+v%10);num[n++]='\n';
 if(g_log_fd>=0){
  ssize_t w=write(g_log_fd,pre,sizeof pre-1);(void)w;
  w=write(g_log_fd,num,(size_t)n);(void)w;fsync(g_log_fd);
 }
 _exit(128+sig);
}
static void log_atexit(void){logmsg("saida normal (atexit)");}
static int log_try_open(const char*dir,const char*name){
 char path[1400];snprintf(path,sizeof path,"%s/%s",dir,name);
 {struct stat st;if(stat(path,&st)==0&&st.st_size>512*1024){char oldp[1450];snprintf(oldp,sizeof oldp,"%s.old",path);rename(path,oldp);}}
 int fd=open(path,O_WRONLY|O_CREAT|O_APPEND,0644);
 if(fd<0)return 0;
 g_log_fd=fd;snprintf(g_log_path,sizeof g_log_path,"%s",path);
 snprintf(g_data_dir,sizeof g_data_dir,"%s",dir);
 return 1;
}
static void log_init(const char*argv0){
 const char*env=getenv("BOOST_LOG_DIR");
 char parent[1200];snprintf(parent,sizeof parent,"%s/..",g_dir);
 const char*home=getenv("HOME");
 int ok=0;
 if(env&&env[0])ok=log_try_open(env,"boost.log");
 if(!ok)ok=log_try_open(g_dir,"boost.log");
 if(!ok)ok=log_try_open(parent,"boost-ports.log");
 if(!ok)ok=log_try_open(".","boost-ports.log");
 if(!ok)ok=log_try_open("..","boost-ports.log");
 if(!ok&&home&&home[0])ok=log_try_open(home,"boost-ports.log");
 if(!ok)ok=log_try_open("/tmp","boost-ports.log");
 signal(SIGSEGV,log_signal);signal(SIGABRT,log_signal);
 signal(SIGBUS,log_signal);signal(SIGILL,log_signal);
 signal(SIGFPE,log_signal);signal(SIGTERM,log_signal);
 signal(SIGINT,log_signal);signal(SIGHUP,log_signal);
 atexit(log_atexit);
 char cwd[1024]="?";if(!getcwd(cwd,sizeof cwd))snprintf(cwd,sizeof cwd,"(getcwd falhou: %s)",strerror(errno));
 struct utsname un;char sysinfo[512]="?";
 if(!uname(&un))snprintf(sysinfo,sizeof sysinfo,"%s %s %s",un.sysname,un.release,un.machine);
 char m[2600];
 logmsg("===== Booster Ports / Emuladores V1.0 - jogos, ports e emuladores - YUKI BITS =====");
 snprintf(m,sizeof m,"abriu: argv0=%s cwd=%s uid=%d pid=%d",argv0?argv0:"?",cwd,(int)getuid(),(int)getpid());logmsg(m);
 snprintf(m,sizeof m,"sistema: %s",sysinfo);logmsg(m);
 snprintf(m,sizeof m,"pasta do app=%s pasta de dados/log=%s arquivo de log=%s",g_dir,g_data_dir,ok?g_log_path:"(nenhum, so stdout)");logmsg(m);
 if(strcmp(g_data_dir,g_dir))
  logmsg("AVISO: boostports sem escrita; log/relatorio/estado vao para a pasta alternativa acima");
}
static int readf(const char*path,char*out,size_t n){FILE*f=fopen(path,"r");if(!f)return 0;size_t r=fread(out,1,n-1,f);fclose(f);out[r]=0;while(r&&strchr("\n\r\t ",out[r-1]))out[--r]=0;return 1;}
static void lang_path(char*p,size_t n){snprintf(p,n,"%s/idioma.txt",g_data_dir);}
static int lang_from_code(const char*v){
 if(!v||!v[0])return -1;
 if(!strncmp(v,"en",2))return LANG_EN;
 if(!strncmp(v,"es",2))return LANG_ES;
 if(!strncmp(v,"ru",2))return LANG_RU;
 if(!strncmp(v,"pt",2))return LANG_PT;
 return -1;
}
static void lang_load(void){
 const char*env=getenv("BOOST_LANG");
 int from_env=lang_from_code(env);
 char p[1200],v[64]="";
 lang_path(p,sizeof p);
 int saved=readf(p,v,sizeof v)?lang_from_code(v):-1;
 if(from_env>=0){g_lang=from_env;g_lang_screen=0;g_lang_first=0;}
 else if(saved>=0){g_lang=saved;g_lang_screen=0;g_lang_first=0;}
 else{g_lang=LANG_PT;g_lang_screen=1;g_lang_first=1;}
 g_lang_sel=g_lang;
 snprintf(g_msg,sizeof g_msg,"%s",T("ESCOLHA E APERTE A","CHOOSE AND PRESS A","ELIGE Y PULSA A","ВЫБЕРИ И НАЖМИ A"));
 {char m[400];snprintf(m,sizeof m,"[idioma] atual=%s salvo=%s primeira=%d arquivo=%s",lang_code(g_lang),saved>=0?lang_code(saved):"nenhum",g_lang_first,p);logmsg(m);}
}
static int lang_save(int lang){
 if(lang<0||lang>=NLANG)return 0;
 g_lang=lang;g_lang_sel=lang;
 char p[1200];lang_path(p,sizeof p);
 FILE*f=fopen(p,"w");
 if(f){fprintf(f,"%s\n",lang_code(lang));fflush(f);fsync(fileno(f));fclose(f);}
 char m[400];snprintf(m,sizeof m,"[idioma] escolhido=%s salvo=%d arquivo=%s",lang_code(lang),f!=NULL,p);logmsg(m);
 snprintf(g_msg,sizeof g_msg,"%s",T("IDIOMA SALVO","LANGUAGE SAVED","IDIOMA GUARDADO","ЯЗЫК СОХРАНЁН"));
 return f!=NULL;
}
static void ui_path(char*p,size_t n){snprintf(p,n,"%s/interface.txt",g_data_dir);}
static int ui_from_code(const char*v){
 if(!v||!v[0])return -1;
 if(!strncmp(v,"simples",7)||!strncmp(v,"simple",6))return UI_SIMPLES;
 if(!strncmp(v,"avancado",8)||!strncmp(v,"advanced",8))return UI_AVANCADO;
 return -1;
}
static const char*ui_code(int mode){return mode==UI_SIMPLES?"simples":"avancado";}
static void ui_load(void){
 const char*env=getenv("BOOST_INTERFACE");
 int from_env=ui_from_code(env);
 char p[1200],v[64]="";
 ui_path(p,sizeof p);
 int saved=readf(p,v,sizeof v)?ui_from_code(v):-1;
 if(from_env>=0){g_ui_mode=from_env;g_ui_screen=0;g_ui_first=0;}
 else if(saved>=0){g_ui_mode=saved;g_ui_screen=0;g_ui_first=0;}
 else{g_ui_mode=UI_SIMPLES;g_ui_screen=1;g_ui_first=1;}
 g_ui_sel=g_ui_mode;
 char m[400];snprintf(m,sizeof m,"[interface] atual=%s salvo=%s primeira=%d arquivo=%s",ui_code(g_ui_mode),saved>=0?ui_code(saved):"nenhum",g_ui_first,p);logmsg(m);
}
static int ui_save(int mode){
 if(mode<0||mode>1)return 0;
 g_ui_mode=mode;g_ui_sel=mode;
 char p[1200];ui_path(p,sizeof p);
 FILE*f=fopen(p,"w");
 if(f){fprintf(f,"%s\n",ui_code(mode));fflush(f);fsync(fileno(f));fclose(f);}
 char m[400];snprintf(m,sizeof m,"[interface] escolhida=%s salvo=%d arquivo=%s",ui_code(mode),f!=NULL,p);logmsg(m);
 snprintf(g_msg,sizeof g_msg,"%s",mode==UI_SIMPLES?T("INTERFACE SIMPLES","SIMPLE INTERFACE","INTERFAZ SIMPLE","ПРОСТОЙ ИНТЕРФЕЙС"):T("INTERFACE AVANCADA","ADVANCED INTERFACE","INTERFAZ AVANZADA","РАСШИРЕННЫЙ ИНТЕРФЕЙС"));
 return f!=NULL;
}
static char g_last_err[256]="";
static int write_direct(const char*path,const char*val){
 int fd=open(path,O_WRONLY|O_TRUNC);
 if(fd<0){snprintf(g_last_err,sizeof g_last_err,"open: %s",strerror(errno));return 0;}
 char buf[300];int len=snprintf(buf,sizeof buf,"%s\n",val);
 ssize_t w=write(fd,buf,len);
 if(w!=len){snprintf(g_last_err,sizeof g_last_err,"write: %s",strerror(errno));close(fd);return 0;}
 if(close(fd)){snprintf(g_last_err,sizeof g_last_err,"close: %s",strerror(errno));return 0;}
 return 1;
}
static int writef(const char*path,const char*val){
 if(write_direct(path,val))return 1;
 if(g_root[0])return 0;
 {char m[900];snprintf(m,sizeof m,"escrita direta falhou (%s); tentando sudo tee sem shell em %s",g_last_err,path);logmsg(m);}
 int pfd[2];
 if(pipe(pfd)!=0){snprintf(g_last_err,sizeof g_last_err,"pipe: %s",strerror(errno));return 0;}
 pid_t pid=fork();
 if(pid<0){int e=errno;close(pfd[0]);close(pfd[1]);snprintf(g_last_err,sizeof g_last_err,"fork: %s",strerror(e));return 0;}
 if(pid==0){
  close(pfd[1]);
  if(dup2(pfd[0],STDIN_FILENO)<0)_exit(126);
  close(pfd[0]);
  int nullfd=open("/dev/null",O_WRONLY);
  if(nullfd>=0){dup2(nullfd,STDOUT_FILENO);dup2(nullfd,STDERR_FILENO);if(nullfd>STDERR_FILENO)close(nullfd);}
  execlp("sudo","sudo","-n","tee",path,(char*)NULL);
  _exit(127);
 }
 close(pfd[0]);
 struct sigaction ign,old;
 memset(&ign,0,sizeof ign);ign.sa_handler=SIG_IGN;sigemptyset(&ign.sa_mask);
 sigaction(SIGPIPE,&ign,&old);
 char buf[300];int len=snprintf(buf,sizeof buf,"%s\\n",val);
 int sent=0;
 while(sent<len){ssize_t n=write(pfd[1],buf+sent,(size_t)(len-sent));if(n<0&&errno==EINTR)continue;if(n<=0)break;sent+=(int)n;}
 close(pfd[1]);
 int status=0;while(waitpid(pid,&status,0)<0){if(errno==EINTR)continue;status=-1;break;}
 sigaction(SIGPIPE,&old,NULL);
 if(sent==len&&status>=0&&WIFEXITED(status)&&WEXITSTATUS(status)==0)return 1;
 snprintf(g_last_err,sizeof g_last_err,"sudo -n tee falhou ou gravacao incompleta (uid=%d)",(int)getuid());
 return 0;
}
static void state_path(char*p,size_t n){snprintf(p,n,"%s/boost-estado.txt",g_data_dir);}

static void boot_marker_path(char*p,size_t n){snprintf(p,n,"%s/boost-boot.txt",g_data_dir);}
static int current_boot_id(char*out,size_t n){
 char p[1200];snprintf(p,sizeof p,"%s/proc/sys/kernel/random/boot_id",g_root);
 return readf(p,out,n)&&out[0];
}
static void boot_marker_save(void){
 char id[128];if(!current_boot_id(id,sizeof id))return;
 char p[1200];boot_marker_path(p,sizeof p);
 FILE*f=fopen(p,"w");if(f){fprintf(f,"%s\n",id);fflush(f);fsync(fileno(f));fclose(f);}
}
static void boot_marker_clear_if_no_state(void){
 char p[1200];state_path(p,sizeof p);struct stat st;
 if(stat(p,&st)||st.st_size==0){char bp[1200];boot_marker_path(bp,sizeof bp);unlink(bp);}
}
static int state_has(const char*path){char p[1200],line[1400];state_path(p,sizeof p);FILE*f=fopen(p,"r");if(!f)return 0;int found=0;while(fgets(line,sizeof line,f)){char*t=strchr(line,'\t');if(t){*t=0;if(!strcmp(line,path))found=1;}}fclose(f);return found;}
static void state_save(const char*path,const char*old){
 boot_marker_save();
 if(state_has(path))return;
 char p[1200];state_path(p,sizeof p);FILE*f=fopen(p,"a");
 if(f){fprintf(f,"%s\t%s\n",path,old);fflush(f);fsync(fileno(f));fclose(f);}
}
static int state_lookup(const char*path,char*out,size_t n){
 char p[1200],line[1400];state_path(p,sizeof p);FILE*f=fopen(p,"r");if(!f)return 0;int found=0;
 while(fgets(line,sizeof line,f)){char*t=strchr(line,'\t');if(t){*t=0;if(!strcmp(line,path)){snprintf(out,n,"%s",t+1);out[strcspn(out,"\r\n")]=0;found=1;}}}
 fclose(f);return found;
}
static const char*state_group_of(const char*path){
 if(!strncmp(path,"novo:",5))return "novo";
 if(!strncmp(path,"cpumax:",7)||!strncmp(path,"cpumax-min:",11))return "cpumax";
 if(!strncmp(path,"gpumax:",7)||!strncmp(path,"gpumax-min:",11))return "gpumax";
 if(!strncmp(path,"gpulock:",8))return "gpulock";
 if(!strncmp(path,"serviceextra:",13)||!strncmp(path,"procextra:",10))return "jogoextra";
 if(!strncmp(path,"rede:",5))return "rede";
 if(!strncmp(path,"zramextra:",10))return "zramextra";
 if(!strncmp(path,"prio:",5))return "prio";
 if(!strncmp(path,"ramauto:",8))return "ramauto";
 if(!strncmp(path,"perfil:",7))return "perfil";
 if(!strncmp(path,"resposta:",9))return "resposta";
 if(!strncmp(path,"extras:",7))return "extras";
 if(!strncmp(path,"audiobuf:",9))return "audiobuf";
 if(!strncmp(path,"irq:",4))return "irq";
 if(strstr(path,"/cpuidle/"))return "cpunodorme";
 if(strstr(path,"/backlight/"))return "brilho";
 if(strstr(path,"comp_algorithm"))return "zramextra";
 if(strstr(path,"scaling_governor")||strstr(path,"scaling_min_freq")||strstr(path,"scaling_max_freq"))return "cpu";
 if(strstr(path,"/devfreq/"))return "gpu";
 if(strstr(path,"swappiness")||strstr(path,"vfs_cache_pressure")||strstr(path,"page-cluster")||strstr(path,"watermark")||strstr(path,"max_map_count")||strstr(path,"min_free_kbytes")||strstr(path,"extra_free_kbytes")||strstr(path,"compaction_proactiveness")||strstr(path,"transparent_hugepage"))return "mem";
 if(!strncmp(path,"service:",8)||!strncmp(path,"proc:",5))return "jogo";
 if(strstr(path,"dirty_")||strstr(path,"/queue/"))return "io";
 return "outro";
}
static int group_on(const char*group){
 char p[1200],line[1400];state_path(p,sizeof p);FILE*f=fopen(p,"r");if(!f)return 0;int found=0;
 while(fgets(line,sizeof line,f)){char*t=strchr(line,'\t');if(t){*t=0;if(!strcmp(state_group_of(line),group))found=1;}}
 fclose(f);return found;
}
static int state_any(void){char p[1200];state_path(p,sizeof p);struct stat st;return stat(p,&st)==0&&st.st_size>0;}
static int state_line_count(void){char p[1200],line[1400];state_path(p,sizeof p);FILE*f=fopen(p,"r");if(!f)return 0;int n=0;while(fgets(line,sizeof line,f))if(strchr(line,'\t'))n++;fclose(f);return n;}
static void state_remove(const char*path){
 char p[1200],line[1400];state_path(p,sizeof p);FILE*f=fopen(p,"r");if(!f)return;
 char keep[1024][1400];int nkept=0,removed=0;
 while(fgets(line,sizeof line,f)){
  char orig[1400];snprintf(orig,sizeof orig,"%s",line);
  char*t=strchr(line,'\t');if(t)*t=0;
  if(t&&!strcmp(line,path)){removed=1;continue;}
  if(nkept<1024)snprintf(keep[nkept++],1400,"%s",orig);
 }
 fclose(f);if(!removed)return;
 if(nkept){FILE*o=fopen(p,"w");if(o){for(int i=0;i<nkept;i++)fputs(keep[i],o);fflush(o);fsync(fileno(o));fclose(o);}}
 else unlink(p);
 boot_marker_clear_if_no_state();
}
static int restore_group(const char*group);
static int restore_cpumax(void); static int restore_gpumax(void);
static int do_cpu(void); static int do_gpu(void); static int do_mem(void); static int do_io(void);
static int do_cpumax(void); static int do_gpumax(void); static int do_gpulock(void);
static int do_jogo(void); static int do_jogo_extra(void); static int do_restore(void); static int do_rede(void);
static int do_brilho(void); static int do_zram_extra(void); static int do_prioridade(void);
static int music_on_pref(void); static void music_set_pref(int on);
static void music_pause(int pause);
static int has_zram(void); static long memavail_kb(void);
static int perfil_affinity_needed(unsigned long long oldmask,long ncpu);
static unsigned long long perfil_game_mask(long ncpu);
static int service_is_active(const char*unit);
static void scheduler_current(const char*buf,char*out,size_t n);
static void services_active_str(char*out,size_t n);
static int apply_one_ex(const char*path,const char*val,int save_state){
 char old[256];if(!readf(path,old,sizeof old)){char m[700];snprintf(m,sizeof m,"FALHA ler %s",path);logmsg(m);return 0;}
 if(!strcmp(old,val)){
  if(save_state&&!state_has(path)){char w[700];snprintf(w,sizeof w,"%s = %s",path,val);smart_already(w);}
  else{char m[600];snprintf(m,sizeof m,"JA ESTAVA %s = %s",path,val);logmsg(m);}
  return 1;}
 if(save_state)state_save(path,old);
 {char m[900];snprintf(m,sizeof m,"antes de escrever %s: %s -> %s",path,old,val);logmsg(m);}
 g_last_err[0]=0;
 int wrote=writef(path,val);
 char now[256]="?";readf(path,now,sizeof now);
 int ok=wrote&&!strcmp(now,val);
 char m[900];
 if(ok)snprintf(m,sizeof m,"OK %s: %s -> %s",path,old,val);
 else snprintf(m,sizeof m,"FALHA %s: %s -> %s (ficou %s; motivo: %s)",path,old,val,now,g_last_err[0]?g_last_err:"escrita aceita mas valor nao mudou");
 logmsg(m);
 if(!ok&&save_state&&!strcmp(now,old)){
  state_remove(path);
  char gm[900];snprintf(gm,sizeof gm,"[estado] %s nao mudou; estado fantasma removido, item nao fica [ON] falso",path);logmsg(gm);
 }
 return ok;
}
static int apply_one(const char*path,const char*val){return apply_one_ex(path,val,1);}

static int apply_prefixed(const char*prefix,const char*path,const char*val){
 char old[256];if(!readf(path,old,sizeof old))return 0;
 if(!strcmp(old,val)){char w[700];snprintf(w,sizeof w,"%s = %s",path,val);smart_already(w);return 1;}
 char key[1500];snprintf(key,sizeof key,"%s:%s",prefix,path);state_save(key,old);
 int r=apply_one_ex(path,val,0);
 if(!r){char now[256]="?";readf(path,now,sizeof now);
  if(!strcmp(now,old)){state_remove(key);
   char m[900];snprintf(m,sizeof m,"[estado] %s nao mudou; estado fantasma removido, item nao fica [ON] falso",path);logmsg(m);}}
 return r;
}

static int apply_min(const char*path,long long minval){
 char old[256];if(!readf(path,old,sizeof old)){char m[700];snprintf(m,sizeof m,"FALHA ler %s",path);logmsg(m);return 0;}
 state_save(path,old);
 long long cur=strtoll(old,NULL,10);
 if(cur>=minval){char w[700];snprintf(w,sizeof w,"%s = %s (>= %lld, nao baixamos)",path,old,minval);smart_already(w);return 1;}
 char t[64];snprintf(t,sizeof t,"%lld",minval);
 return apply_one(path,t);
}
static long long parse_ll(const char*s){char*e=NULL;long long v=strtoll(s,&e,10);return e==s?0:v;}
static long long highest_freq(const char*s){long long best=0;const char*p=s;while(*p){while(*p&&!isdigit((unsigned char)*p))p++;if(!*p)break;char*e=NULL;long long v=strtoll(p,&e,10);if(v>best)best=v;p=e;}return best;}

static int cpu_one_dir(const char*dir){
 char gov[1300],availf[1300],minf[1300],maxf[1300],curf[1300];
 snprintf(gov,sizeof gov,"%s/scaling_governor",dir);
 snprintf(availf,sizeof availf,"%s/scaling_available_frequencies",dir);
 snprintf(minf,sizeof minf,"%s/scaling_min_freq",dir);
 snprintf(maxf,sizeof maxf,"%s/scaling_max_freq",dir);
 snprintf(curf,sizeof curf,"%s/scaling_cur_freq",dir);
 char af[1024]="?",mn[64]="?",mx[64]="?",cu[64]="?",gv[64]="?";
 readf(availf,af,sizeof af);readf(minf,mn,sizeof mn);readf(maxf,mx,sizeof mx);
 readf(curf,cu,sizeof cu);readf(gov,gv,sizeof gv);
 long long avail_max=highest_freq(af);
 long long cap=parse_ll(mx);
 char m[2200];
 snprintf(m,sizeof m,"[cpu] %s governor=%s atual=%lld kHz min=%s max=%s disponiveis=[%s] maior_da_tabela=%lld kHz (CPU PERFORMANCE respeita o teto atual %lld kHz)",
          dir,gv,parse_ll(cu),mn,mx,af,avail_max,cap);
 logmsg(m);
 if(avail_max>0&&avail_max<=1296000)
  logmsg("[cpu] AVISO: tabela deste aparelho so vai ate 1296 MHz; 1512 MHz exige DTB/kernel com esse passo - nao forcado");
 else if(cap>0&&avail_max>cap)
  logmsg("[cpu] tabela lista passo acima do teto atual; CPU PERFORMANCE nao libera - isso e o DESBLOQUEAR CPU MAX (opcional, com aviso)");
 int ok=0;
 if(!strcmp(gv,"performance")&&cap>0&&parse_ll(mn)>=cap){
  char w[500];snprintf(w,sizeof w,"CPU %s governor=performance piso=%s teto=%lld kHz",dir,mn,cap);
  smart_already(w);return 1;
 }
 ok+=apply_one(gov,"performance");
 if(cap>0){
  char t[64];snprintf(t,sizeof t,"%lld",cap);
  ok+=apply_one(minf,t);
 }else logmsg("[cpu] sem scaling_max_freq legivel; so governor aplicado");
 return ok;
}
static int for_each_cpufreq(int (*fn)(const char*dir),const char*tag){
 char full[1200];snprintf(full,sizeof full,"%s/sys/devices/system/cpu/cpu*/cpufreq",g_root);
 glob_t g;int ok=0,found=0;
 char seen[16][4096];int nseen=0;
 if(!glob(full,0,NULL,&g)){
  for(size_t i=0;i<g.gl_pathc;i++){
   char real[4096];const char*key=g.gl_pathv[i];
   if(realpath(g.gl_pathv[i],real))key=real;
   int dup=0;for(int k=0;k<nseen;k++)if(!strcmp(seen[k],key))dup=1;
   if(dup||nseen>=16)continue;
   snprintf(seen[nseen++],4096,"%s",key);
   found++;ok+=fn(g.gl_pathv[i]);
  }
  globfree(&g);
 }
 char m[300];snprintf(m,sizeof m,"[%s] cpufreq encontrados=%d ok=%d",tag,found,ok);logmsg(m);
 return ok;
}
static int do_cpu(void){return for_each_cpufreq(cpu_one_dir,"cpu");}

static int cpumax_one_dir(const char*dir){
 char availf[1300],minf[1300],maxf[1300],curf[1300],cpuinfo[1300];
 snprintf(availf,sizeof availf,"%s/scaling_available_frequencies",dir);
 snprintf(minf,sizeof minf,"%s/scaling_min_freq",dir);
 snprintf(maxf,sizeof maxf,"%s/scaling_max_freq",dir);
 snprintf(curf,sizeof curf,"%s/scaling_cur_freq",dir);
 snprintf(cpuinfo,sizeof cpuinfo,"%s/cpuinfo_max_freq",dir);
 char af[1024]="?",mn[64]="?",mx[64]="?",cu[64]="?",ci[64]="?";
 readf(availf,af,sizeof af);readf(minf,mn,sizeof mn);readf(maxf,mx,sizeof mx);
 readf(curf,cu,sizeof cu);readf(cpuinfo,ci,sizeof ci);
 long long avail_max=highest_freq(af);
 long long target=avail_max>0?avail_max:parse_ll(ci);
 long long cap=parse_ll(mx);
 char m[2200];
 snprintf(m,sizeof m,"[cpumax] PERIGO confirmado pelo usuario: %s atual=%lld kHz min=%s teto_atual=%lld kHz maior_da_tabela=%lld kHz disponiveis=[%s]",
          dir,parse_ll(cu),mn,cap,target,af);
 logmsg(m);
 if(target<=0){logmsg("[cpumax] sem tabela/cpuinfo_max_freq legiveis; nada liberado");return 0;}
 if(target<=1296000)
  logmsg("[cpumax] AVISO: tabela so vai ate 1296 MHz; 1512 MHz exige DTB/kernel com esse passo - nao forcado");

 char orig_min[64];snprintf(orig_min,sizeof orig_min,"%s",mn);
 char saved[64];if(state_lookup(minf,saved,sizeof saved))snprintf(orig_min,sizeof orig_min,"%s",saved);
 char key[1400];
 snprintf(key,sizeof key,"cpumax-min:%s",minf);state_save(key,orig_min);
 snprintf(key,sizeof key,"cpumax:%s",maxf);state_save(key,mx);
 if(cap>=target){
  snprintf(m,sizeof m,"[cpumax] teto atual %lld kHz ja e o maior passo da tabela; nada para desbloquear",cap);
  logmsg(m);
  return 1;
 }
 char t[64];snprintf(t,sizeof t,"%lld",target);

 return apply_one_ex(maxf,t,0);
}
static int do_cpumax(void){
 logmsg("[cpumax] DESBLOQUEAR CPU MAX: liberando o maior passo da tabela, acima do teto atual do sistema. Pode esquentar, gastar bateria e travar; RESTAURAR volta o teto original.");
 return for_each_cpufreq(cpumax_one_dir,"cpumax");
}
static void fmt_mhz(char*out,size_t n,long long hz){
 if(hz<=0)snprintf(out,n,"nao informado");
 else if(hz>=1000000)snprintf(out,n,"%lld MHz",(hz+500000)/1000000);
 else if(hz>=1000)snprintf(out,n,"%lld MHz",(hz+500)/1000);
 else snprintf(out,n,"%lld Hz",hz);
}

static int gpu_one_dir(const char*dir){
 char gov[1300],avail[1300],availf[1300],minf[1300],maxf[1300],curf[1300];
 snprintf(gov,sizeof gov,"%s/governor",dir);
 snprintf(avail,sizeof avail,"%s/available_governors",dir);
 snprintf(availf,sizeof availf,"%s/available_frequencies",dir);
 snprintf(minf,sizeof minf,"%s/min_freq",dir);
 snprintf(maxf,sizeof maxf,"%s/max_freq",dir);
 snprintf(curf,sizeof curf,"%s/cur_freq",dir);
 char av[256]="?",af[1024]="?",mn[64]="?",mx[64]="?",cu[64]="?",gv[64]="?";
 readf(avail,av,sizeof av);readf(availf,af,sizeof af);readf(minf,mn,sizeof mn);readf(maxf,mx,sizeof mx);
 readf(curf,cu,sizeof cu);readf(gov,gv,sizeof gv);
 long long cur_hz=parse_ll(cu),min_hz=parse_ll(mn),max_hz=parse_ll(mx);
 long long avail_max_hz=highest_freq(af);
 long long target_hz=max_hz>0?max_hz:avail_max_hz;
 struct stat st;char mode[32]="?";
 if(!stat(gov,&st))snprintf(mode,sizeof mode,"%04o uid=%d",(unsigned)(st.st_mode&07777),(int)st.st_uid);
 char m[2200],cur_s[64],min_s[64],max_s[64],avail_max_s[64];
 fmt_mhz(cur_s,sizeof cur_s,cur_hz);fmt_mhz(min_s,sizeof min_s,min_hz);
 fmt_mhz(max_s,sizeof max_s,max_hz);fmt_mhz(avail_max_s,sizeof avail_max_s,avail_max_hz);
 snprintf(m,sizeof m,"[gpu] %s governor=%s disponiveis=[%s] frequencias_disponiveis=[%s] atual=%s min=%s max=%s maior_disponivel=%s arquivo=%s processo_uid=%d",
          dir,gv,av,af,cur_s,min_s,max_s,avail_max_s,mode,(int)getuid());
 logmsg(m);

 if((!strcmp(gv,"performance")||(target_hz>0&&min_hz>=target_hz&&cur_hz>=target_hz))){
  char w[600];snprintf(w,sizeof w,"GPU %s governor=%s atual=%s piso=%s teto=%s",dir,gv,cur_s,min_s,max_s);
  smart_already(w);
  {char pp[1400],old[64]="";snprintf(pp,sizeof pp,"%s/polling_interval",dir);
   struct stat pst;if(!stat(pp,&pst)){readf(pp,old,sizeof old);if(apply_one(pp,"10")&&strcmp(old,"10"))g_action_changed=1;}}
  return 1;
 }
 {char pp[1400],old[64]="";snprintf(pp,sizeof pp,"%s/polling_interval",dir);
  struct stat pst;if(!stat(pp,&pst)){readf(pp,old,sizeof old);if(apply_one(pp,"10")&&strcmp(old,"10"))g_action_changed=1;}}
 {char pp[1400];snprintf(pp,sizeof pp,"%s/simple_ondemand/upthreshold",dir);
  struct stat pst;if(!stat(pp,&pst))apply_one(pp,"65");}
 {char pp[1400];snprintf(pp,sizeof pp,"%s/simple_ondemand/downdifferential",dir);
  struct stat pst;if(!stat(pp,&pst))apply_one(pp,"10");}
 logmsg("[estabilidade] histerese GPU: sobe cedo (upthreshold 65) e desce devagar (downdifferential 10), sem ficar subindo/descendo clock");
 int has_perf=strstr(av,"performance")!=NULL;
 if(has_perf&&apply_one(gov,"performance"))return 1;
 if(!has_perf){
  snprintf(m,sizeof m,"[gpu] governor performance nao disponivel neste aparelho (disponiveis: %s)",av);logmsg(m);
 }else logmsg("[gpu] escrita do governor recusada; usando plano B min_freq=max_freq");
 if(target_hz>0&&min_hz>=target_hz){
  char target_s[64];fmt_mhz(target_s,sizeof target_s,target_hz);
  if(cur_hz>=target_hz)
   snprintf(m,sizeof m,"[gpu] ja esta em %s, maior frequencia disponivel; nada para mudar",target_s);
  else
   snprintf(m,sizeof m,"[gpu] piso ja travado em %s, maior frequencia disponivel; nada para mudar",target_s);
  logmsg(m);
  state_save(minf,mn);
  return 1;
 }
 if(target_hz>0){
  char target[64];snprintf(target,sizeof target,"%lld",target_hz);
  logmsg("[gpu] plano B: min_freq = maior frequencia disponivel/max_freq");
  return apply_one(minf,target);
 }
 logmsg("[gpu] sem max_freq nem available_frequencies legiveis; nada aplicado neste devfreq");
 return 0;
}
static int do_gpu(void){
 static const char*pats[]={
  "/sys/class/devfreq/*gpu*","/sys/class/devfreq/*dmc*","/sys/class/devfreq/*mali*",
  "/sys/devices/platform/*/devfreq/*gpu*","/sys/devices/platform/*/devfreq/*dmc*",
  "/sys/devices/platform/*gpu*/devfreq/*",NULL};
 char seen[16][4096];int nseen=0,ok=0,found=0;
 for(int i=0;pats[i];i++){
  char full[1400];snprintf(full,sizeof full,"%s%s",g_root,pats[i]);
  glob_t g;if(glob(full,0,NULL,&g))continue;
  for(size_t j=0;j<g.gl_pathc;j++){
   char gov[1400];snprintf(gov,sizeof gov,"%s/governor",g.gl_pathv[j]);
   struct stat st;if(stat(gov,&st))continue;
   char real[4096];const char*key=g.gl_pathv[j];
   if(realpath(g.gl_pathv[j],real))key=real;
   int dup=0;for(int k=0;k<nseen;k++)if(!strcmp(seen[k],key))dup=1;
   if(dup||nseen>=16)continue;
   snprintf(seen[nseen++],4096,"%s",key);
   found++;ok+=gpu_one_dir(g.gl_pathv[j]);
  }
  globfree(&g);
 }
 char m[300];snprintf(m,sizeof m,"[gpu] devfreq encontrados=%d ok=%d",found,ok);logmsg(m);
 return ok;
}
static int apply_root(const char*rel,const char*val){char p[1200];snprintf(p,sizeof p,"%s%s",g_root,rel);struct stat st;if(stat(p,&st)){char m[500];snprintf(m,sizeof m,"[extra] nao disponivel neste aparelho: %s",rel);logmsg(m);return 0;}return apply_one(p,val);}
static int has_zram(void){char full[1200];snprintf(full,sizeof full,"%s/sys/block/zram*",g_root);glob_t g;int found=0;if(!glob(full,0,NULL,&g)){found=g.gl_pathc>0;globfree(&g);}return found;}
static long meminfo_kb(const char*key){char p[1200],buf[8192];snprintf(p,sizeof p,"%s/proc/meminfo",g_root);if(!readf(p,buf,sizeof buf))return 0;char*s=strstr(buf,key);return s?strtol(s+strlen(key),NULL,10):0;}

static double psi_mem_avg10(void){
 char pp[1200],buf[1024]="";
 snprintf(pp,sizeof pp,"%s/proc/pressure/memory",g_root);
 if(!readf(pp,buf,sizeof buf))return -1;
 char*q=strstr(buf,"avg10=");
 return q?atof(q+6):-1;
}
static int swap_used_pct(void){
 long t=meminfo_kb("SwapTotal:"),f=meminfo_kb("SwapFree:");
 return t>0?(int)((t-f)*100/t):0;
}
static int smart_swappiness(int zram,long*avail_mb_out,long*total_mb_out){
 long total=meminfo_kb("MemTotal:"),avail=meminfo_kb("MemAvailable:");
 long swap_total=meminfo_kb("SwapTotal:"),swap_free=meminfo_kb("SwapFree:");
 if(avail_mb_out)*avail_mb_out=avail/1024;
 if(total_mb_out)*total_mb_out=total/1024;
 int pct=total>0?(int)(avail*100/total):50;
 int swap_used_pct=swap_total>0?(int)((swap_total-swap_free)*100/swap_total):0;
 int v;
 if(!zram)v=pct<15?40:60;
 else if(pct>=40)v=80;
 else if(pct>=25)v=90;
 else if(pct>=15)v=100;
 else v=swap_used_pct>=60?60:85;
 if(swap_used_pct>=75&&v>50)v=50;
 char m[500];
 snprintf(m,sizeof m,"[inteligencia] swappiness adaptativo: zram=%s RAM disponivel=%ldMB (%d%% de %ldMB) swap_usado=%d%% -> swappiness=%d (sem empurrar demais para swap em jogo pesado)",
  zram?"sim":"nao",avail/1024,pct,total/1024,swap_used_pct,v);
 {double psi=psi_mem_avg10();
  if(psi>=0){char pm[300];snprintf(pm,sizeof pm,"[estabilidade] PSI memoria avg10=%.2f swap_usado=%d%% (thrash evitado: swappiness nao sobe com swap cheio)",psi,swap_used_pct);logmsg(pm);}}
 logmsg(m);
 return v;
}
static int do_mem(void){
 int ok=0,zram=has_zram();
 char m[300];snprintf(m,sizeof m,"[memoria] zram=%s swap_total=%ldMB swap_livre=%ldMB",zram?"presente":"ausente",meminfo_kb("SwapTotal:")/1024,meminfo_kb("SwapFree:")/1024);logmsg(m);
 {char sv[16];snprintf(sv,sizeof sv,"%d",smart_swappiness(zram,NULL,NULL));
  ok+=apply_root("/proc/sys/vm/swappiness",sv);}
 ok+=apply_root("/proc/sys/vm/vfs_cache_pressure","50");

 if(zram)ok+=apply_root("/proc/sys/vm/page-cluster","0");
 else logmsg("[memoria] sem zram: page-cluster mantido (ajuda swap em cartao)");
 ok+=apply_root("/proc/sys/vm/watermark_scale_factor","125");
 ok+=apply_root("/proc/sys/vm/watermark_boost_factor","0");
 {char pp[1200];snprintf(pp,sizeof pp,"%s/proc/sys/vm/max_map_count",g_root);
  struct stat st;if(!stat(pp,&st))ok+=apply_min(pp,262144);
  else logmsg("[memoria] max_map_count nao disponivel neste aparelho");}

 {long total_kb=meminfo_kb("MemTotal:");
  long reserve=total_kb>0?total_kb/64:16384;
  if(reserve<8192)reserve=8192;
 if(reserve>65536)reserve=65536;
  char pp[1200];snprintf(pp,sizeof pp,"%s/proc/sys/vm/min_free_kbytes",g_root);
  struct stat st;if(!stat(pp,&st))ok+=apply_min(pp,reserve);
  else logmsg("[memoria] min_free_kbytes nao disponivel neste aparelho");}
 ok+=apply_root("/proc/sys/vm/compaction_proactiveness","40");
 ok+=apply_root("/proc/sys/vm/extra_free_kbytes","8192");

 {char pp[1200],buf[512]="";snprintf(pp,sizeof pp,"%s/sys/kernel/mm/transparent_hugepage/enabled",g_root);
  if(readf(pp,buf,sizeof buf)&&strstr(buf,"madvise")){
   char cur[128];scheduler_current(buf,cur,sizeof cur);
   if(strcmp(cur,"madvise")){state_save(pp,cur);g_last_err[0]=0;
    int w=writef(pp,"madvise");char now[512]="",tok[128]="";
    if(readf(pp,now,sizeof now))scheduler_current(now,tok,sizeof tok);
    int r=w&&!strcmp(tok,"madvise");ok+=r;
    char m[600];snprintf(m,sizeof m,"%s [memoria] THP %s -> madvise",r?"OK":"FALHA",cur);logmsg(m);
   }else{state_save(pp,cur);ok++;logmsg("[memoria] THP ja estava em madvise");}
  }else logmsg("[memoria] THP madvise nao disponivel neste aparelho; nada alterado");}
 {char pp[1200],buf[512]="";snprintf(pp,sizeof pp,"%s/sys/kernel/mm/transparent_hugepage/defrag",g_root);
  if(readf(pp,buf,sizeof buf)&&strstr(buf,"defer+madvise")){
   char cur[128];scheduler_current(buf,cur,sizeof cur);
   if(strcmp(cur,"defer+madvise")){state_save(pp,cur);
    int w=writef(pp,"defer+madvise");char now[512]="",tok[128]="";
    if(readf(pp,now,sizeof now))scheduler_current(now,tok,sizeof tok);
    ok+=w&&!strcmp(tok,"defer+madvise");
   }else{state_save(pp,cur);ok++;}
  }}
 {long total=meminfo_kb("MemTotal:"),avail=meminfo_kb("MemAvailable:");
  int pct=total>0?(int)(avail*100/total):50;
  if(pct<25){
   sync();if(!g_root[0])writef("/proc/sys/vm/drop_caches","2");
   char cm[400];snprintf(cm,sizeof cm,"[inteligencia] RAM disponivel %d%%: limpei so cache de nomes uma vez (drop_caches=2, nunca =3); nenhum processo foi fechado",pct);logmsg(cm);
  }else{
   char cm[400];snprintf(cm,sizeof cm,"[inteligencia] RAM disponivel %d%%: sem limpar cache, nao precisa e limpar na hora errada engasga",pct);logmsg(cm);
   smart_already("cache de arquivos (RAM com folga, sem drop_caches)");
  }}
 return ok;
}
static void scheduler_current(const char*buf,char*out,size_t n){
 const char*a=strchr(buf,'['),*b=a?strchr(a,']'):NULL;
 if(a&&b&&(size_t)(b-a-1)<n){memcpy(out,a+1,b-a-1);out[b-a-1]=0;}
 else snprintf(out,n,"%s",buf);
}
static int apply_scheduler(const char*path){
 char buf[512],cur[128];if(!readf(path,buf,sizeof buf))return 0;
 scheduler_current(buf,cur,sizeof cur);
 const char*target=strstr(buf,"mq-deadline")?"mq-deadline":(strstr(buf,"bfq")?"bfq":(strstr(buf,"deadline")?"deadline":(strstr(buf,"none")?"none":NULL)));
 char m[900];snprintf(m,sizeof m,"[io] %s atual=%s disponiveis=[%s] alvo=%s",path,cur,buf,target?target:"nenhum seguro");logmsg(m);
 if(!target)return 0;
 if(!strcmp(cur,target)){state_save(path,cur);return 1;}
 state_save(path,cur);
 g_last_err[0]=0;int wrote=writef(path,target);
 char nowbuf[512]="?",now[128]="?";if(readf(path,nowbuf,sizeof nowbuf))scheduler_current(nowbuf,now,sizeof now);
 int ok=wrote&&!strcmp(now,target);
 snprintf(m,sizeof m,"%s IO scheduler %s: %s -> %s%s%s",ok?"OK":"FALHA",path,cur,target,ok?"":" motivo: ",ok?"":g_last_err);logmsg(m);
 return ok;
}

static double sd_read_benchmark(void){
 if(g_sd_read_mbs>=0)return g_sd_read_mbs;
 g_sd_read_mbs=0;
 const char*env=getenv("BOOST_SD_READ_MBS");
 if(env&&env[0]){g_sd_read_mbs=atof(env);
  char m[300];snprintf(m,sizeof m,"[inteligencia] benchmark SD (ambiente de teste): %.1f MB/s somente leitura",g_sd_read_mbs);logmsg(m);
  return g_sd_read_mbs;}
 if(g_root[0]){logmsg("[inteligencia] benchmark SD pulado em aparelho falso (BOOST_ROOT); readahead padrao");return 0;}
 const char*cands[]={"/userdata/roms/ports","/roms/ports","/userdata","/roms","/",NULL};
 char path[1400]="";
 for(int i=0;cands[i];i++){struct stat st;if(!stat(cands[i],&st)&&S_ISDIR(st.st_mode)){snprintf(path,sizeof path,"%s",cands[i]);break;}}
 if(!path[0]){logmsg("[inteligencia] benchmark SD: nenhuma pasta conhecida legivel; readahead padrao");return 0;}
 DIR*d=opendir(path);if(!d)return 0;
 char file[1600]="";long long best=0;struct dirent*e;
 while((e=readdir(d))){
  if(e->d_name[0]=='.')continue;
  char fp[1600];snprintf(fp,sizeof fp,"%s/%s",path,e->d_name);
  struct stat st;if(stat(fp,&st)||!S_ISREG(st.st_mode))continue;
  if(st.st_size>best){best=st.st_size;snprintf(file,sizeof file,"%s",fp);}
 }
 closedir(d);
 if(!file[0]||best<1048576){logmsg("[inteligencia] benchmark SD: sem arquivo legivel de 1MB+ na pasta conhecida; readahead padrao");return 0;}
 int fd=open(file,O_RDONLY);
 if(fd<0)return 0;
 static char buf[262144];
 long long want=best<8388608?best:8388608,got=0;
 struct timespec t0,t1;clock_gettime(CLOCK_MONOTONIC,&t0);
 while(got<want){ssize_t r=read(fd,buf,sizeof buf);if(r<=0)break;got+=r;}
 clock_gettime(CLOCK_MONOTONIC,&t1);close(fd);
 double dt=(t1.tv_sec-t0.tv_sec)+(t1.tv_nsec-t0.tv_nsec)/1e9;
 if(got>0&&dt>0.001)g_sd_read_mbs=(got/1048576.0)/dt;
 char m[700];
 snprintf(m,sizeof m,"[inteligencia] benchmark SD somente leitura: %.1f MB/s lendo %lld KB de arquivo existente (pode vir do cache; sem escrita, sem arquivo de teste)",
  g_sd_read_mbs,got/1024);
 logmsg(m);
 return g_sd_read_mbs;
}
static int smart_readahead_kb(void){
 double mbs=sd_read_benchmark();
 int kb=mbs<=0?1024:(mbs<15?512:(mbs<40?1024:2048));
 char m[300];snprintf(m,sizeof m,"[inteligencia] readahead adaptativo: SD %.1f MB/s -> %d KB",mbs,kb);logmsg(m);
 return kb;
}
static int do_io(void){
 int ok=0;
 ok+=apply_root("/proc/sys/vm/dirty_background_ratio","5");
 ok+=apply_root("/proc/sys/vm/dirty_ratio","15");
 ok+=apply_root("/proc/sys/vm/dirty_writeback_centisecs","500");
 ok+=apply_root("/proc/sys/vm/dirty_expire_centisecs","3000");
 static const char*pats[]={"/sys/block/mmcblk*","/sys/block/sd*","/sys/block/nvme*n*",NULL};
 for(int i=0;pats[i];i++){
  char full[1200];snprintf(full,sizeof full,"%s%s",g_root,pats[i]);glob_t g;
  if(glob(full,0,NULL,&g))continue;
  for(size_t j=0;j<g.gl_pathc;j++){
   const char*base=strrchr(g.gl_pathv[j],'/');base=base?base+1:g.gl_pathv[j];
   if(strchr(base,'p')&&strstr(base,"mmcblk"))continue;
   char path[1400];
   snprintf(path,sizeof path,"%s/queue/scheduler",g.gl_pathv[j]);ok+=apply_scheduler(path);
   snprintf(path,sizeof path,"%s/queue/read_ahead_kb",g.gl_pathv[j]);
   struct stat st;if(!stat(path,&st)){char rav[16];snprintf(rav,sizeof rav,"%d",smart_readahead_kb());ok+=apply_one(path,rav);}

   snprintf(path,sizeof path,"%s/queue/nr_requests",g.gl_pathv[j]);
   if(!stat(path,&st))ok+=apply_one(path,"256");
   snprintf(path,sizeof path,"%s/queue/iostats",g.gl_pathv[j]);
   if(!stat(path,&st))ok+=apply_one(path,"0");
   snprintf(path,sizeof path,"%s/queue/add_random",g.gl_pathv[j]);
   if(!stat(path,&st))ok+=apply_one(path,"0");
   snprintf(path,sizeof path,"%s/queue/rq_affinity",g.gl_pathv[j]);
   if(!stat(path,&st))ok+=apply_one(path,"1");
  }
  globfree(&g);
 }
 return ok;
}

static const char*g_service_units[]={"smbd","nmbd","samba","filebrowser",NULL};
static const char*g_service_procs[]={"smbd","nmbd","filebrowser",NULL};
static const char*g_extra_units[]={"transmission-daemon","transmission","deluge-daemon","deluged","aria2c","minidlna","plexmediaserver","docker",NULL};
static const char*g_extra_procs[]={NULL};
static char g_services_cache[256]="";static time_t g_services_cache_t=0;
static void services_cache_clear(void){g_services_cache[0]=0;g_services_cache_t=0;}
static int have_systemctl(void){return !access("/usr/bin/systemctl",X_OK)||!access("/bin/systemctl",X_OK)||!access("/usr/sbin/systemctl",X_OK)||!access("/sbin/systemctl",X_OK);}
static int service_is_active(const char*unit){
 const char*dir=getenv("BOOST_SERVICE_DIR");
 if(dir){char p[1200],v[64]="";snprintf(p,sizeof p,"%s/%s",dir,unit);return readf(p,v,sizeof v)&&!strcmp(v,"active");}
 if(g_root[0])return 0;
 char cmd[300];snprintf(cmd,sizeof cmd,"systemctl is-active --quiet %s 2>/dev/null",unit);
 return system(cmd)==0;
}
static int service_set(const char*unit,int start){
 const char*dir=getenv("BOOST_SERVICE_DIR");
 if(dir){char p[1200];snprintf(p,sizeof p,"%s/%s",dir,unit);
  FILE*f=fopen(p,"w");if(!f)return 0;fprintf(f,"%s\n",start?"active":"inactive");fclose(f);
  services_cache_clear();return service_is_active(unit)==start;}
 if(g_root[0])return 0;
 char cmd[400];
 snprintf(cmd,sizeof cmd,"sudo -n systemctl %s %s >/dev/null 2>&1",start?"start":"stop",unit);
 if(system(cmd)!=0){
  snprintf(cmd,sizeof cmd,"systemctl %s %s >/dev/null 2>&1",start?"start":"stop",unit);
  system(cmd);
 }
 services_cache_clear();
 return service_is_active(unit)==start;
}
static void services_active_str(char*out,size_t n){
 time_t now=time(NULL);
 if(g_services_cache[0]&&now-g_services_cache_t<5){snprintf(out,n,"%s",g_services_cache);return;}
 char list[256]="";int found=0;
 if(getenv("BOOST_SERVICE_DIR")||have_systemctl()){
  for(int i=0;g_service_units[i];i++)if(service_is_active(g_service_units[i])){
   if(found)strncat(list,", ",sizeof list-strlen(list)-1);
   strncat(list,g_service_units[i],sizeof list-strlen(list)-1);found++;
  }
 }else if(!g_root[0]){
  for(int i=0;g_service_procs[i];i++){
   char cmd[200];snprintf(cmd,sizeof cmd,"pgrep -x %s 2>/dev/null",g_service_procs[i]);
   FILE*pp=popen(cmd,"r");char buf[256]="";if(pp){size_t r=fread(buf,1,sizeof buf-1,pp);buf[r]=0;pclose(pp);}
   if(buf[0]){if(found)strncat(list,", ",sizeof list-strlen(list)-1);
    strncat(list,g_service_procs[i],sizeof list-strlen(list)-1);found++;}
  }
 }
 snprintf(g_services_cache,sizeof g_services_cache,"%s",found?list:"nenhum conhecido ativo");
 g_services_cache_t=now;
 snprintf(out,n,"%s",g_services_cache);
}
static int do_services_generic(const char**units,const char**procs,const char*prefix,const char*proc_prefix,const char*none_key,const char*label,int allow_sigstop){
 int ok=0,found=0;
 char m0[400];snprintf(m0,sizeof m0,"[%s] parando servicos conhecidos da lista fechada se ativos; restaurar religa exatamente os parados",label);logmsg(m0);
 if(getenv("BOOST_SERVICE_DIR")||have_systemctl()){
  for(int i=0;units[i];i++){
   const char*u=units[i];
   if(!service_is_active(u)){char m[300];snprintf(m,sizeof m,"[%s] servico %s nao estava ativo; nada a parar",label,u);logmsg(m);continue;}
   found++;char key[160];snprintf(key,sizeof key,"%s%s",prefix,u);state_save(key,"active");
   int r=service_set(u,0);ok+=r;
   char m[400];snprintf(m,sizeof m,"%s [%s] servico %s parado (restaurar religa)%s",r?"OK":"FALHA",label,u,r?"":" - continua ativo, veja permissoes");logmsg(m);
  }
 }else if(allow_sigstop&&!g_root[0]){

  for(int i=0;procs[i];i++){
   char cmd[200];snprintf(cmd,sizeof cmd,"pgrep -x %s 2>/dev/null",procs[i]);
   FILE*pp=popen(cmd,"r");char buf[512]="";if(pp){size_t r=fread(buf,1,sizeof buf-1,pp);buf[r]=0;pclose(pp);}
   char*save=NULL;for(char*tok=strtok_r(buf," \n",&save);tok;tok=strtok_r(NULL," \n",&save)){
    int pid=atoi(tok);if(pid<=1)continue;found++;
    char key[80];snprintf(key,sizeof key,"%s%d",proc_prefix,pid);state_save(key,procs[i]);
    int r=kill(pid,SIGSTOP)==0;ok+=r;
    char m[400];snprintf(m,sizeof m,"%s [%s] processo %s pid=%d pausado com SIGSTOP (restaurar retoma)",r?"OK":"FALHA",label,procs[i],pid);logmsg(m);
   }
  }
 }
 if(!found&&!allow_sigstop){

  char m[500];snprintf(m,sizeof m,"[%s] indisponivel neste aparelho: sem systemctl ou nenhuma unidade extra ativa; nada parado e Syncthing nao e tocado (SIGSTOP nele prendeu a tela no Knulli)",label);logmsg(m);
  snprintf(g_action_detail,sizeof g_action_detail,"%s indisponivel: so para servico via systemctl e nenhuma unidade extra estava ativa; nada alterado. Syncthing nao e pausado.",label);
  return 1;
 }
 if(!found){
  state_save(none_key,"active");
  {char w[300];snprintf(w,sizeof w,"servicos %s ja parados",label);smart_already(w);}
  char m[400];snprintf(m,sizeof m,"[%s] nenhum servico conhecido estava ativo; nada parado (honesto: sem ganho aqui)",label);logmsg(m);
  snprintf(g_action_detail,sizeof g_action_detail,"%s: nenhum servico da lista estava ativo; nada parado.",label);
  return 1;
 }
 g_action_changed=1;
 snprintf(g_action_detail,sizeof g_action_detail,"%s: %d servico(s) conhecido(s) parado(s); restaurar religa.",label,found);
 services_cache_clear();
 return ok;
}
static int do_jogo(void){
 logmsg("[jogo] prioridade do jogo nao e forcada aqui; veja PRIORIDADE/AFINIDADE com jogo rodando");
 return do_services_generic(g_service_units,g_service_procs,"service:","proc:","service:none","jogo",1);
}
static int do_jogo_extra(void){
 return do_services_generic(g_extra_units,g_extra_procs,"serviceextra:","procextra:","serviceextra:none","jogo-extra",0);
}

static int for_each_devfreq(int (*fn)(const char*dir),const char*tag){
 static const char*pats[]={
  "/sys/class/devfreq/*gpu*","/sys/class/devfreq/*dmc*","/sys/class/devfreq/*mali*",
  "/sys/devices/platform/*/devfreq/*gpu*","/sys/devices/platform/*/devfreq/*dmc*",
  "/sys/devices/platform/*gpu*/devfreq/*",NULL};
 char seen[16][4096];int nseen=0,ok=0,found=0;
 for(int i=0;pats[i];i++){
  char full[1400];snprintf(full,sizeof full,"%s%s",g_root,pats[i]);
  glob_t g;if(glob(full,0,NULL,&g))continue;
  for(size_t j=0;j<g.gl_pathc;j++){
   char gov[1400];snprintf(gov,sizeof gov,"%s/governor",g.gl_pathv[j]);
   struct stat st;if(stat(gov,&st))continue;
   char real[4096];const char*key=g.gl_pathv[j];
   if(realpath(g.gl_pathv[j],real))key=real;
   int dup=0;for(int k=0;k<nseen;k++)if(!strcmp(seen[k],key))dup=1;
   if(dup||nseen>=16)continue;
   snprintf(seen[nseen++],4096,"%s",key);
   found++;ok+=fn(g.gl_pathv[j]);
  }
  globfree(&g);
 }
 char m[300];snprintf(m,sizeof m,"[%s] devfreq encontrados=%d ok=%d",tag,found,ok);logmsg(m);
 if(!found)snprintf(g_action_detail,sizeof g_action_detail,"%s: nenhum devfreq de GPU encontrado neste aparelho.",tag);
 return ok;
}
static int gpumax_one_dir(const char*dir){
 char availf[1300],minf[1300],maxf[1300],curf[1300];
 snprintf(availf,sizeof availf,"%s/available_frequencies",dir);
 snprintf(minf,sizeof minf,"%s/min_freq",dir);
 snprintf(maxf,sizeof maxf,"%s/max_freq",dir);
 snprintf(curf,sizeof curf,"%s/cur_freq",dir);
 char af[1024]="?",mn[64]="?",mx[64]="?",cu[64]="?";
 readf(availf,af,sizeof af);readf(minf,mn,sizeof mn);readf(maxf,mx,sizeof mx);readf(curf,cu,sizeof cu);
 long long target=highest_freq(af),cap=parse_ll(mx);
 char m[2200],cs[64],ms[64],ts[64];
 fmt_mhz(cs,sizeof cs,parse_ll(cu));fmt_mhz(ms,sizeof ms,cap);fmt_mhz(ts,sizeof ts,target);
 snprintf(m,sizeof m,"[gpumax] PERIGO confirmado: %s atual=%s min=%s teto_atual=%s maior_da_tabela=%s disponiveis=[%s]",dir,cs,mn,ms,ts,af);logmsg(m);
 if(target<=0){logmsg("[gpumax] sem available_frequencies legivel; nada liberado");return 0;}
 char orig_min[64];snprintf(orig_min,sizeof orig_min,"%s",mn);
 char saved[64],key[1500];
 snprintf(key,sizeof key,"gpulock:%s",minf);
 if(state_lookup(key,saved,sizeof saved))snprintf(orig_min,sizeof orig_min,"%s",saved);
 else if(state_lookup(minf,saved,sizeof saved))snprintf(orig_min,sizeof orig_min,"%s",saved);
 snprintf(key,sizeof key,"gpumax-min:%s",minf);state_save(key,orig_min);
 snprintf(key,sizeof key,"gpumax:%s",maxf);state_save(key,mx);
 if(cap>=target){
  snprintf(m,sizeof m,"[gpumax] teto atual %s ja e o maior passo da tabela; nada para desbloquear",ms);logmsg(m);
  snprintf(g_action_detail,sizeof g_action_detail,"GPU: teto atual %s ja e o maior passo da tabela; nada desbloqueado.",ms);
  return 1;
 }
 char t[64];snprintf(t,sizeof t,"%lld",target);
 int r=apply_one_ex(maxf,t,0);
 if(r){g_action_changed=1;snprintf(g_action_detail,sizeof g_action_detail,"GPU desbloqueada: teto %s -> %s (maior passo da tabela). Combine com GPU PERFORMANCE/TRAVADA.",ms,ts);}
 return r;
}
static int do_gpumax(void){
 logmsg("[gpumax] DESBLOQUEAR GPU MAX: maior passo da tabela, acima do teto atual. Calor/bateria/travamento possiveis; RESTAURAR volta.");
 return for_each_devfreq(gpumax_one_dir,"gpumax");
}
static int gpulock_one_dir(const char*dir){
 char availf[1300],minf[1300],maxf[1300],curf[1300];
 snprintf(availf,sizeof availf,"%s/available_frequencies",dir);
 snprintf(minf,sizeof minf,"%s/min_freq",dir);
 snprintf(maxf,sizeof maxf,"%s/max_freq",dir);
 snprintf(curf,sizeof curf,"%s/cur_freq",dir);
 char af[1024]="?",mn[64]="?",mx[64]="?",cu[64]="?";
 readf(availf,af,sizeof af);readf(minf,mn,sizeof mn);readf(maxf,mx,sizeof mx);readf(curf,cu,sizeof cu);
 long long cap=parse_ll(mx),target=cap>0?cap:highest_freq(af);
 char m[1600],ts[64],ms[64];fmt_mhz(ts,sizeof ts,target);fmt_mhz(ms,sizeof ms,parse_ll(mn));
 snprintf(m,sizeof m,"[gpulock] %s atual=%s piso=%s teto_vigente=%s",dir,cu,ms,ts);logmsg(m);
 if(target<=0){logmsg("[gpulock] sem teto legivel; nada travado");return 0;}
 char key[1500];snprintf(key,sizeof key,"gpulock:%s",minf);state_save(key,mn);
 if(parse_ll(mn)>=target){
  logmsg("[gpulock] piso ja esta no teto vigente; nada para mudar");
  snprintf(g_action_detail,sizeof g_action_detail,"GPU ja travada no piso %s (teto vigente).",ms);
  return 1;
 }
 char t[64];snprintf(t,sizeof t,"%lld",target);
 g_last_err[0]=0;int wrote=writef(minf,t);
 char now[64]="?";readf(minf,now,sizeof now);
 int r=wrote&&parse_ll(now)>=target;
 snprintf(m,sizeof m,"%s [gpulock] piso %s -> %s%s%s",r?"OK":"FALHA",ms,ts,r?"":" motivo: ",r?"":g_last_err);logmsg(m);
 if(r){g_action_changed=1;snprintf(g_action_detail,sizeof g_action_detail,"GPU travada: piso %s -> %s. Calor/bateria maiores.",ms,ts);}
 return r;
}
static int do_gpulock(void){return for_each_devfreq(gpulock_one_dir,"gpulock");}

static int do_rede(void){

 if(getenv("BOOST_SERVICE_DIR")||have_systemctl()){
  static const char*units[]={"wpa_supplicant","bluetooth",NULL};
  for(int i=0;units[i];i++)if(service_is_active(units[i])){
   char key[200];snprintf(key,sizeof key,"rede:service:%s",units[i]);
   if(!state_has(key)){state_save(key,"active");
    int r=service_set(units[i],0);
    char m[500];snprintf(m,sizeof m,"%s [rede] servico %s parado via systemctl (modo aviao)",r?"OK":"FALHA",units[i]);logmsg(m);
    if(r)g_action_changed=1;
   }
  }
 }
 char full[1200];snprintf(full,sizeof full,"%s/sys/class/rfkill/rfkill*",g_root);
 glob_t g;int found=0,ok=0,blocked=0;
 if(!glob(full,0,NULL,&g)){
  for(size_t i=0;i<g.gl_pathc;i++){
   char typep[1400],softp[1400],type[64]="?",soft[64]="?";
   snprintf(typep,sizeof typep,"%s/type",g.gl_pathv[i]);readf(typep,type,sizeof type);
   snprintf(softp,sizeof softp,"%s/soft",g.gl_pathv[i]);
   if(!readf(softp,soft,sizeof soft))continue;
   found++;
   char m[800];snprintf(m,sizeof m,"[rede] rfkill %s tipo=%s soft=%s",g.gl_pathv[i],type,soft);logmsg(m);
   if(parse_ll(soft)!=0)continue;
   char key[1500];snprintf(key,sizeof key,"rede:%s",softp);state_save(key,soft);
   g_last_err[0]=0;int wrote=writef(softp,"1");
   char now[64]="?";readf(softp,now,sizeof now);
   int r=wrote&&parse_ll(now)==1;ok+=r;blocked+=r;
   snprintf(m,sizeof m,"%s [rede] %s bloqueado via rfkill%s%s",r?"OK":"FALHA",type,r?"":" motivo: ",r?"":g_last_err);logmsg(m);
  }
  globfree(&g);
 }
 if(!found){

  if((getenv("BOOST_SERVICE_DIR")||have_systemctl())&&service_is_active("bluetooth")){
   state_save("rede:service:bluetooth","active");
   int r=service_set("bluetooth",0);
   if(r){g_action_changed=1;snprintf(g_action_detail,sizeof g_action_detail,"Rede/BT: servico bluetooth parado; restaurar religa.");}
   return r;
  }
  state_save("rede:none","active");
  logmsg("[rede] sem rfkill nem bluetooth ativo; nada bloqueado (honesto: 0%)");
  snprintf(g_action_detail,sizeof g_action_detail,"Rede/BT: sem rfkill nem bluetooth ativo; nada bloqueado.");
  return 1;
 }
 if(!blocked&&ok==0){

  if(!group_on("rede"))state_save("rede:none","active");
  snprintf(g_action_detail,sizeof g_action_detail,"Rede/BT: ja estava bloqueado ou o sistema recusou; veja boost.log.");
  return group_on("rede")?1:0;
 }
 g_action_changed=1;
 snprintf(g_action_detail,sizeof g_action_detail,"Rede/BT: %d radio(s) bloqueado(s) via rfkill; restaurar desbloqueia.",blocked);
 return ok;
}

static int do_brilho(void){
 char full[1200];snprintf(full,sizeof full,"%s/sys/class/backlight/*",g_root);
 glob_t g;int found=0,ok=0;
 if(!glob(full,0,NULL,&g)){
  for(size_t i=0;i<g.gl_pathc;i++){
   char bp[1400],mp[1400],bv[64]="?",mv[64]="?";
   snprintf(bp,sizeof bp,"%s/brightness",g.gl_pathv[i]);
   snprintf(mp,sizeof mp,"%s/max_brightness",g.gl_pathv[i]);
   if(!readf(bp,bv,sizeof bv))continue;
   readf(mp,mv,sizeof mv);
   long long cur=parse_ll(bv),mx=parse_ll(mv);
   if(mx<=0)mx=cur>0?cur:255;
   long long floor_v=mx/5;if(floor_v<1)floor_v=1;
   long long target=cur*60/100;if(target<floor_v)target=floor_v;
   found++;
   char m[900];snprintf(m,sizeof m,"[brilho] %s atual=%lld max=%lld alvo=%lld (60%%, piso legivel %lld)",bp,cur,mx,target,floor_v);logmsg(m);
   state_save(bp,bv);
   if(cur<=target){
    logmsg("[brilho] ja esta no nivel de economia ou abaixo; nada para mudar");
    snprintf(g_action_detail,sizeof g_action_detail,"Brilho ja estava em nivel economico (%lld/%lld); nada mudou. 0%% FPS.",cur,mx);
    ok++;
    continue;
   }
   char t[64];snprintf(t,sizeof t,"%lld",target);
   int r=apply_one_ex(bp,t,0);ok+=r;
   if(r){g_action_changed=1;snprintf(g_action_detail,sizeof g_action_detail,"Brilho %lld -> %lld (max %lld): bateria/calor, 0%% FPS.",cur,target,mx);}
  }
  globfree(&g);
 }
 if(!found){
  logmsg("[brilho] nenhum backlight encontrado; nada alterado");
  snprintf(g_action_detail,sizeof g_action_detail,"Brilho: nenhum backlight encontrado neste aparelho; nada alterado.");
  return 1;
 }
 return ok;
}

static long long clean_dir_recursive(const char*path,int depth){
 if(depth>12)return 0;
 struct stat st;
 if(lstat(path,&st))return 0;
 if(S_ISLNK(st.st_mode))return 0;
 if(S_ISREG(st.st_mode)){
  long long sz=st.st_size;
  if(unlink(path)==0)return sz;
  return 0;
 }
 if(!S_ISDIR(st.st_mode))return 0;
 long long total=0;
 DIR*d=opendir(path);if(!d)return 0;
 struct dirent*e;
 while((e=readdir(d))){
  if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;
  char child[1600];snprintf(child,sizeof child,"%s/%s",path,e->d_name);
  total+=clean_dir_recursive(child,depth+1);
 }
 closedir(d);
 rmdir(path);
 return total;
}
static int do_limpar_cache(void){
 const char*home=getenv("BOOST_CACHE_HOME");
 if(!home||!home[0])home=getenv("HOME");
 if(!home||!home[0]){logmsg("[limpar] sem HOME; nada apagado");snprintf(g_action_detail,sizeof g_action_detail,"Limpeza: sem HOME; nada apagado.");return 1;}
 static const char*rel[]={
  "/.cache/mesa_shader_cache","/.cache/mesa_shader_cache_db",
  "/.cache/radv_builtin_shaders","/.cache/nvidia/GLCache",
  "/.cache/retroarch/shaders","/.cache/dolphin-emu/Shaders",
  "/.cache/ppsspp","/.cache/flycast","/.cache/duckstation/shaders",
  "/.cache/PCSX2/shaders","/.cache/melonDS/shaders",NULL};
 long long total=0;int dirs=0;
 for(int i=0;rel[i];i++){
  char path[1600];snprintf(path,sizeof path,"%s%s",home,rel[i]);
  if(!strstr(path,"/.cache/"))continue;
  struct stat st;if(lstat(path,&st)||S_ISLNK(st.st_mode))continue;
  long long got=clean_dir_recursive(path,0);
  if(got>0||S_ISDIR(st.st_mode)){
   dirs++;total+=got;
   char m[900];snprintf(m,sizeof m,"[limpar] cache regeneravel removido: %s (%.1f MB)",path,got/1048576.0);logmsg(m);
  }
 }
 sync();
 if(total>0)g_action_changed=1;
 snprintf(g_action_detail,sizeof g_action_detail,"Limpeza de shaders/temp: %.1f MB liberados em %d cache(s) regeneravel(is). Saves/configs/roms nao tocados.",total/1048576.0,dirs);
 char m[600];snprintf(m,sizeof m,"[limpar] total liberado %.1f MB em %d diretorio(s) de cache",total/1048576.0,dirs);logmsg(m);
 return 1;
}

static int do_zram_extra(void){
 char full[1200];snprintf(full,sizeof full,"%s/sys/block/zram*",g_root);
 glob_t g;int found=0,ok=0;
 if(!glob(full,0,NULL,&g)){
  for(size_t i=0;i<g.gl_pathc;i++){
   char ap[1400],dp[1400],up[1400],algo[512]="?",disksize[64]="?",used[64]="?";
   snprintf(ap,sizeof ap,"%s/comp_algorithm",g.gl_pathv[i]);
   snprintf(dp,sizeof dp,"%s/disksize",g.gl_pathv[i]);
   snprintf(up,sizeof up,"%s/mem_used_total",g.gl_pathv[i]);
   if(!readf(ap,algo,sizeof algo))continue;
   readf(dp,disksize,sizeof disksize);readf(up,used,sizeof used);
   char cur[128];scheduler_current(algo,cur,sizeof cur);
   const char*target=strstr(algo,"lz4")?"lz4":(strstr(algo,"zstd")?"zstd":NULL);
   found++;

   {char ip[1400];snprintf(ip,sizeof ip,"%s/idle",g.gl_pathv[i]);
    struct stat ist;if(!stat(ip,&ist)){
     int w=writef(ip,"all");
     char im[700];snprintf(im,sizeof im,"%s [zram-extra] idle=all em %s (paginas paradas marcadas)",w?"OK":"FALHA",g.gl_pathv[i]);logmsg(im);
     if(w)g_action_changed=1;
    }else logmsg("[zram-extra] idle nao exposto neste kernel; nada alterado");}
   char m[1200];
   snprintf(m,sizeof m,"[zram-extra] %s algoritmo atual=%s disponiveis=[%s] disksize=%s uso=%s (sem criar/redimensionar)",g.gl_pathv[i],cur,algo,disksize,used);logmsg(m);
   if(!target){
    logmsg("[zram-extra] nem lz4 nem zstd disponiveis; nada alterado");
    snprintf(g_action_detail,sizeof g_action_detail,"ZRAM extra: nem lz4 nem zstd disponiveis; nada alterado. Nao cria/redimensiona zram.");
    continue;
   }
   if(!strcmp(cur,target)){
    char key[1500];snprintf(key,sizeof key,"zramextra:%s",ap);state_save(key,cur);
    logmsg("[zram-extra] ja esta no algoritmo alvo; nada para mudar");
    snprintf(g_action_detail,sizeof g_action_detail,"ZRAM extra: ja estava em %s; nada mudou.",cur);
    ok++;
   }else{
    g_last_err[0]=0;int wrote=writef(ap,target);
    char nowbuf[512]="?",now[128]="?";
    if(readf(ap,nowbuf,sizeof nowbuf))scheduler_current(nowbuf,now,sizeof now);
    int r=wrote&&!strcmp(now,target);
    if(r){
     char key[1500];snprintf(key,sizeof key,"zramextra:%s",ap);state_save(key,cur);
     g_action_changed=1;ok++;
     snprintf(g_action_detail,sizeof g_action_detail,"ZRAM extra: algoritmo %s -> %s. Nao criou nem redimensionou zram.",cur,target);
    }else{
     snprintf(m,sizeof m,"[zram-extra] kernel recusou trocar algoritmo com zram em uso (%s); indisponivel, nada fingido",g_last_err[0]?g_last_err:"valor nao mudou");logmsg(m);
     snprintf(g_action_detail,sizeof g_action_detail,"ZRAM extra indisponivel: kernel recusou trocar o algoritmo com a zram em uso. Nada fingido, nao cria/redimensiona.");
    }
    snprintf(m,sizeof m,"%s [zram-extra] algoritmo %s -> %s",r?"OK":"FALHA",cur,target);logmsg(m);
   }
  }
  globfree(&g);
 }
 if(!found){
  logmsg("[zram-extra] nenhuma zram encontrada; nada alterado (nao criamos zram)");
  snprintf(g_action_detail,sizeof g_action_detail,"ZRAM extra: nenhuma zram neste aparelho; nada alterado. Nao criamos zram.");
  return 1;
 }
 if(ok&&has_zram()){
  char pp[1200];snprintf(pp,sizeof pp,"%s/proc/sys/vm/swappiness",g_root);
  char old[64]="?";
  if(readf(pp,old,sizeof old)){
   char key[1500];snprintf(key,sizeof key,"zramextra:%s",pp);state_save(key,old);
   if(strcmp(old,"100")&&writef(pp,"100"))g_action_changed=1;
  }
 }
 return ok;
}

static const char*g_known_procs[]={"retroarch","dolphin-emu","dolphin","ppsspp","PPSSPPSDL","duckstation","pcsx2","mupen64plus","flycast","drastic","drastic-arm","yuzu","ryujinx","citra","azahar","melonds","melonDS","openbor","solarus","love","godot",NULL};
static int proc_is_known(const char*comm){
 for(int i=0;g_known_procs[i];i++)if(!strcmp(comm,g_known_procs[i]))return 1;
 return 0;
}
static int do_prioridade(void){
 char procroot[1200];snprintf(procroot,sizeof procroot,"%s/proc",g_root);
 DIR*d=opendir(procroot);
 if(!d){logmsg("[prio] /proc nao abriu; nada aplicado");return 0;}
 int found=0,ok=0;
 long ncpu=sysconf(_SC_NPROCESSORS_ONLN);if(ncpu<1)ncpu=1;if(ncpu>64)ncpu=64;
 cpu_set_t all;CPU_ZERO(&all);
 {unsigned long long gm=perfil_game_mask(ncpu);for(long i=0;i<ncpu;i++)if(gm&(1ULL<<i))CPU_SET(i,&all);}
 struct dirent*e;
 while((e=readdir(d))){
  if(!isdigit((unsigned char)e->d_name[0]))continue;
  int pid=atoi(e->d_name);if(pid<=1||pid==(int)getpid())continue;
  char cp[1400],comm[128]="";
  snprintf(cp,sizeof cp,"%s/%d/comm",procroot,pid);
  if(!readf(cp,comm,sizeof comm))continue;
  comm[strcspn(comm,"\r\n")]=0;
  if(!proc_is_known(comm))continue;
  found++;
  errno=0;int oldnice=getpriority(PRIO_PROCESS,pid);
  if(oldnice==-1&&errno){
   char m[500];snprintf(m,sizeof m,"[prio] %s pid=%d: getpriority falhou (%s); pulando",comm,pid,strerror(errno));logmsg(m);
   continue;
  }
  cpu_set_t oldset;CPU_ZERO(&oldset);
  unsigned long long oldmask=0;
  if(sched_getaffinity(pid,sizeof oldset,&oldset)==0)
   for(long i=0;i<64;i++)if(CPU_ISSET(i,&oldset))oldmask|=1ULL<<i;
  long oldio=-1;
#ifdef SYS_ioprio_get
  oldio=syscall(SYS_ioprio_get,1,pid);
#endif
  char key[80],val[128];
  snprintf(key,sizeof key,"prio:%d",pid);
  snprintf(val,sizeof val,"%d:%llx:%ld",oldnice,oldmask,oldio);
  state_save(key,val);
  int target=-2;
  int r1=oldnice<=target?1:setpriority(PRIO_PROCESS,pid,target)==0;
  if(!r1)r1=setpriority(PRIO_PROCESS,pid,-1)==0;
  int need_aff=perfil_affinity_needed(oldmask,ncpu);
  int r2=need_aff?sched_setaffinity(pid,sizeof all,&all)==0:1;
  if(!need_aff){char w[300];snprintf(w,sizeof w,"afinidade de %s pid=%d ja nos nucleos do jogo (ultimo livre para IRQ)",comm,pid);smart_already(w);}
  int r3=0;
#ifdef SYS_ioprio_set
  r3=syscall(SYS_ioprio_set,1,pid,(2<<13)|4)==0;
#endif
  int r=r1||r2||r3;ok+=r;
  if(r&&(oldnice>target||need_aff))g_action_changed=1;
  char m[700];
  snprintf(m,sizeof m,"%s [prio] %s pid=%d nice %d->%d (alvo fino %d, sem exagerar) afinidade %llx->%s ionice %ld->best-effort/4",
   r?"OK":"FALHA",comm,pid,oldnice,getpriority(PRIO_PROCESS,pid),target,oldmask,need_aff?"nucleos do jogo (IRQ longe)":"ja nos nucleos do jogo",oldio);logmsg(m);
 }
 closedir(d);
 if(!found){
  logmsg("[prio] nenhum emulador/port conhecido rodando; nada aplicado (abra o jogo e tente de novo)");
  snprintf(g_action_detail,sizeof g_action_detail,"Prioridade: nenhum emulador/port conhecido rodando; nada aplicado. Abra o jogo e tente de novo.");
  return 1;
 }
 if(!ok){
  snprintf(g_action_detail,sizeof g_action_detail,"Prioridade: processo conhecido encontrado, mas o sistema recusou os ajustes (permissao); nada fingido.");
  return 0;
 }
 snprintf(g_action_detail,sizeof g_action_detail,"Prioridade/afinidade aplicada a %d processo(s) conhecido(s) rodando (nice pode exigir permissao; veja boost.log); restaurar volta os originais.",found);
 return ok;
}

static int daemon_interval_ms(void){
 const char*e=getenv("BOOST_DAEMON_INTERVAL_MS");
 int v=e?atoi(e):30000;if(v<100)v=100;if(v>300000)v=300000;return v;
}
static void daemon_log(const char*file,const char*msg){
 char path[1400];snprintf(path,sizeof path,"%s/%s",g_data_dir,file);
 FILE*f=fopen(path,"a");if(!f)return;
 time_t t=time(NULL);struct tm tmv;localtime_r(&t,&tmv);char when[64];
 strftime(when,sizeof when,"%Y-%m-%d %H:%M:%S",&tmv);
 fprintf(f,"[%s] %s\n",when,msg);fflush(f);fsync(fileno(f));fclose(f);
}
static int daemon_alive(const char*pidfile){
 char path[1400],v[64]="";snprintf(path,sizeof path,"%s/%s",g_data_dir,pidfile);
 if(!readf(path,v,sizeof v))return 0;
 int pid=atoi(v);if(pid<=1)return 0;
 return kill(pid,0)==0||errno==EPERM;
}
static int daemon_start(const char*mode,const char*pidfile,const char*prefix,const char*label){
 if(daemon_alive(pidfile)){
  char m[500];snprintf(m,sizeof m,"[%s] ja rodando; nao duplicado",prefix);logmsg(m);
  snprintf(g_action_detail,sizeof g_action_detail,"%s ja estava rodando em segundo plano; nao duplicado.",label);
  return 1;
 }
 char exe[1200];ssize_t n=readlink("/proc/self/exe",exe,sizeof exe-1);
 if(n<=0){snprintf(g_action_detail,sizeof g_action_detail,"%s indisponivel: nao achei o proprio binario para o segundo plano.",label);return 0;}
 exe[n]=0;
 pid_t pid=fork();
 if(pid<0){snprintf(g_action_detail,sizeof g_action_detail,"%s indisponivel: fork recusado (%s).",label,strerror(errno));return 0;}
 if(pid==0){
  setsid();
  int fd=open("/dev/null",O_RDWR);
  if(fd>=0){dup2(fd,0);dup2(fd,1);dup2(fd,2);if(fd>2)close(fd);}
  execl(exe,exe,mode,g_data_dir,(char*)NULL);
  _exit(127);
 }

 int alive=0;
 for(int i=0;i<20;i++){if(kill(pid,0)==0){alive=1;break;}struct timespec ts={0,50000000};nanosleep(&ts,NULL);}
 if(!alive){snprintf(g_action_detail,sizeof g_action_detail,"%s nao subiu em segundo plano; nada fingido.",label);return 0;}
 char path[1400];snprintf(path,sizeof path,"%s/%s",g_data_dir,pidfile);
 FILE*f=fopen(path,"w");if(f){fprintf(f,"%d\n",(int)pid);fflush(f);fsync(fileno(f));fclose(f);}
 char key[200];snprintf(key,sizeof key,"%s:%d",prefix,(int)pid);state_save(key,label);
 g_action_changed=1;
 char m[600];snprintf(m,sizeof m,"[%s] segundo plano iniciado pid=%d (continua apos sair; desligar/restaurar para)",prefix,(int)pid);logmsg(m);
 snprintf(g_action_detail,sizeof g_action_detail,"%s ligada em segundo plano (pid %d); continua apos sair para jogar. Desligar ou RESTAURAR para.",label,(int)pid);
 return 1;
}
static int do_ram_auto(void){return daemon_start("--ram-daemon","boost-ram.pid","ramauto","RAM automatica");}
static int do_perfil(void){return daemon_start("--perfil-daemon","boost-perfil.pid","perfil","Perfil global");}

static int ram_daemon_main(void){
 daemon_log("boost-ram.log","RAM automatica fina iniciada: so sob pressao real, cooldown longo, nunca drop_caches=3, nunca mata processo nem pausa servico");
 long last_drop=0,last_compact=0;
 int low_streak=0;
 for(;;){
  long total=meminfo_kb("MemTotal:"),avail=meminfo_kb("MemAvailable:");
  long threshold=total>0?total/12:81920;
  if(threshold<65536)threshold=65536;
  const char*ov=getenv("BOOST_RAM_PRESSURE_KB");
  if(ov&&atol(ov)>0)threshold=atol(ov);
  double psi=psi_mem_avg10();
  int psi_high=psi>=5.0;
  if((avail>0&&avail<threshold)||psi_high)low_streak++;else low_streak=0;
  if(((avail>0&&avail<threshold)||psi_high)&&low_streak>=2&&(long)time(NULL)-last_compact>=180){
   char m[700];
   snprintf(m,sizeof m,"pressao de RAM: disponivel %ld MB (limite %ld MB) PSI avg10=%.2f swap_usado=%d%%; compactando so agora, no momento certo",avail/1024,threshold/1024,psi,swap_used_pct());
   daemon_log("boost-ram.log",m);
   char pp[1200];snprintf(pp,sizeof pp,"%s/proc/sys/vm/compact_memory",g_root);
   writef(pp,"1");last_compact=(long)time(NULL);
   long avail2=meminfo_kb("MemAvailable:");
   snprintf(m,sizeof m,"apos compactar: disponivel %ld MB",avail2/1024);
   daemon_log("boost-ram.log",m);
   long now=(long)time(NULL);
   if(avail2>0&&avail2<threshold/2&&swap_used_pct()<75&&now-last_drop>=900){
    char dp[1200];snprintf(dp,sizeof dp,"%s/proc/sys/vm/drop_caches",g_root);
    if(writef(dp,"2")){
     last_drop=now;
     long avail3=meminfo_kb("MemAvailable:");
     snprintf(m,sizeof m,"ainda muito apertado: limpei so cache de nomes (drop_caches=2, nunca =3); disponivel %ld MB; proxima limpeza so daqui a 15 min",avail3/1024);
     daemon_log("boost-ram.log",m);
    }
   }
  }
  if(swap_used_pct()>=75&&(long)time(NULL)-last_compact>=180){
   char m[400];snprintf(m,sizeof m,"swap em %d%%: sem drop_caches para nao causar thrash; so compactacao sob pressao",swap_used_pct());
   daemon_log("boost-ram.log",m);last_compact=(long)time(NULL);
  }
  int ms=daemon_interval_ms();
  struct timespec ts={ms/1000,(long)(ms%1000)*1000000L};nanosleep(&ts,NULL);
 }
 return 0;
}

static int perfil_nice_for(const char*comm){
 if(!strcmp(comm,"dolphin-emu")||!strcmp(comm,"dolphin")||!strcmp(comm,"ppsspp")||
    !strcmp(comm,"PPSSPPSDL")||!strcmp(comm,"duckstation")||!strcmp(comm,"pcsx2")||
    !strcmp(comm,"yuzu")||!strcmp(comm,"ryujinx")||!strcmp(comm,"citra")||!strcmp(comm,"azahar"))
  return -3;
 if(!strcmp(comm,"retroarch"))return -2;
 return -1;
}
static unsigned long long perfil_game_mask(long ncpu){
 if(ncpu>=4)return (1ULL<<(ncpu-1))-1;
 return ncpu>=64?~0ULL:((1ULL<<ncpu)-1);
}
static int perfil_affinity_needed(unsigned long long oldmask,long ncpu){
 unsigned long long want=perfil_game_mask(ncpu);
 return oldmask!=0&&(oldmask&want)!=want;
}
static int perfil_daemon_main(void){
 daemon_log("boost-perfil.log","Perfil global iniciado: espera emulador/port conhecido abrir");
 int seen[128];int nseen=0;
 for(;;){
  char procroot[1200];snprintf(procroot,sizeof procroot,"%s/proc",g_root);
  DIR*d=opendir(procroot);
  if(d){
   long ncpu=sysconf(_SC_NPROCESSORS_ONLN);if(ncpu<1)ncpu=1;if(ncpu>64)ncpu=64;
   cpu_set_t all;CPU_ZERO(&all);
   {unsigned long long gm=perfil_game_mask(ncpu);for(long i=0;i<ncpu;i++)if(gm&(1ULL<<i))CPU_SET(i,&all);}
   struct dirent*e;
   while((e=readdir(d))){
    if(!isdigit((unsigned char)e->d_name[0]))continue;
    int pid=atoi(e->d_name);if(pid<=1||pid==(int)getpid())continue;
    int dup=0;for(int i=0;i<nseen;i++)if(seen[i]==pid)dup=1;
    if(dup)continue;
    char cp[1400],comm[128]="";
    snprintf(cp,sizeof cp,"%s/%d/comm",procroot,pid);
    if(!readf(cp,comm,sizeof comm))continue;
    comm[strcspn(comm,"\r\n")]=0;
    if(!proc_is_known(comm))continue;
    if(nseen<128)seen[nseen++]=pid;
    errno=0;int oldnice=getpriority(PRIO_PROCESS,pid);
    if(oldnice==-1&&errno)continue;
    cpu_set_t oldset;CPU_ZERO(&oldset);unsigned long long oldmask=0;
    if(sched_getaffinity(pid,sizeof oldset,&oldset)==0)
     for(long i=0;i<64;i++)if(CPU_ISSET(i,&oldset))oldmask|=1ULL<<i;
    long oldio=-1;
#ifdef SYS_ioprio_get
    oldio=syscall(SYS_ioprio_get,1,pid);
#endif
    char key[80],val[128];
    snprintf(key,sizeof key,"prio:%d",pid);
    snprintf(val,sizeof val,"%d:%llx:%ld",oldnice,oldmask,oldio);
    if(!state_has(key))state_save(key,val);
    int target=perfil_nice_for(comm);
    int r1=oldnice<=target?1:setpriority(PRIO_PROCESS,pid,target)==0;
    if(!r1)r1=setpriority(PRIO_PROCESS,pid,-1)==0;
    int need_aff=perfil_affinity_needed(oldmask,ncpu);
    int r2=need_aff?sched_setaffinity(pid,sizeof all,&all)==0:1;
    int r3=0;
#ifdef SYS_ioprio_set
    r3=syscall(SYS_ioprio_set,1,pid,(2<<13)|4)==0;
#endif
    char m[700];
    snprintf(m,sizeof m,"perfil fino aplicado: %s pid=%d nice %d->%d (alvo %d) afinidade=%s ionice=%s",
     comm,pid,oldnice,getpriority(PRIO_PROCESS,pid),target,need_aff?"nucleos do jogo, IRQ no ultimo":"ja nos nucleos do jogo, nao reaplicada",r3?"best-effort/4":"sem mudanca");
    daemon_log("boost-perfil.log",m);
    {char ep[1400];snprintf(ep,sizeof ep,"%s/proc/%d/exe",procroot,pid);
     int efd=open(ep,O_RDONLY);
     if(efd>=0){
#ifdef POSIX_FADV_WILLNEED
      int fr=posix_fadvise(efd,0,0,POSIX_FADV_WILLNEED);
#else
      int fr=-1;
#endif
      close(efd);
      char wm[400];snprintf(wm,sizeof wm,"cache aquecido somente leitura: %s pid=%d fadvise_willneed=%s (sem escrita, sem apagar nada)",comm,pid,fr==0?"ok":"recusado");
      daemon_log("boost-perfil.log",wm);
     }}
    (void)r1;(void)r2;
   }
   closedir(d);
  }
  int ms=daemon_interval_ms();
  struct timespec ts={ms/1000,(long)(ms%1000)*1000000L};nanosleep(&ts,NULL);
 }
 return 0;
}
static int do_resposta(void){
 int found=0,ok=0;
 logmsg("[estabilidade] frame pacing: vsync so onde o aparelho expoe arquivo conhecido; sem forcar vsync quebrado nem prender quadro a toa");
 struct{const char*rel;const char*val;const char*what;} tries[]={
  {"/sys/class/graphics/fb0/vsync","1","vsync do framebuffer"},
  {"/sys/module/snd_hda_intel/parameters/power_save","0","economia do som"},
  {"/sys/module/snd_ac97_codec/parameters/power_save","0","economia do som"},
  {"/sys/module/usbcore/parameters/autosuspend","-1","autosuspend USB/controle"},
  {"/sys/module/usbhid/parameters/mousepoll","1","polling de controle USB"},
  {NULL,NULL,NULL}};
 for(int i=0;tries[i].rel;i++){
  char path[1400];snprintf(path,sizeof path,"%s%s",g_root,tries[i].rel);
  struct stat st;if(stat(path,&st))continue;
  found++;
  int r=apply_prefixed("resposta",path,tries[i].val);ok+=r;
  char m[700];snprintf(m,sizeof m,"%s [resposta] %s: %s = %s",r?"OK":"FALHA",tries[i].what,path,tries[i].val);logmsg(m);
  if(r)g_action_changed=1;
 }
 if(!found){
  logmsg("[resposta] nenhum arquivo conhecido de vsync/som/controle neste aparelho; indisponivel, nada alterado");
  snprintf(g_action_detail,sizeof g_action_detail,"Resposta indisponivel neste aparelho: sem arquivo conhecido de vsync/som/controle. Nada alterado, 0%% de FPS.");
  return 0;
 }
 snprintf(g_action_detail,sizeof g_action_detail,"Resposta tela/som/controle: %d ajuste(s) aplicado(s) onde o aparelho expoe. 0%% de FPS; restaurar volta.",ok);
 return ok;
}
static int do_cpu_nodorme(void){
 char full[1200];snprintf(full,sizeof full,"%s/sys/devices/system/cpu/cpu*/cpuidle/state*/disable",g_root);
 glob_t g;int found=0,ok=0;
 if(!glob(full,0,NULL,&g)){
  for(size_t i=0;i<g.gl_pathc;i++){
   if(strstr(g.gl_pathv[i],"/state0/"))continue;
   found++;int r=apply_one(g.gl_pathv[i],"1");ok+=r;
   if(r)g_action_changed=1;
  }
  globfree(&g);
 }
 if(!found){
  logmsg("[cpu-sem-dormir] cpuidle nao exposto neste aparelho; indisponivel, nada alterado");
  snprintf(g_action_detail,sizeof g_action_detail,"CPU sem dormir indisponivel: cpuidle nao exposto neste aparelho. Nada alterado.");
  return 0;
 }
 snprintf(g_action_detail,sizeof g_action_detail,"CPU sem dormir: %d estado(s) profundo(s) desligado(s). Bateria/calor maiores; restaurar religa.",ok);
 return ok;
}
static int do_irq(void){
 char ipath[1200],buf[16384]="";
 snprintf(ipath,sizeof ipath,"%s/proc/interrupts",g_root);
 if(!readf(ipath,buf,sizeof buf)){
  snprintf(g_action_detail,sizeof g_action_detail,"IRQ indisponivel: /proc/interrupts nao legivel. Nada alterado.");
  return 0;
 }
 long ncpu=sysconf(_SC_NPROCESSORS_ONLN);if(ncpu<2){
  snprintf(g_action_detail,sizeof g_action_detail,"IRQ: aparelho de 1 nucleo; nao ha para onde mover. Nada alterado.");
  return 0;
 }
 char target[32];snprintf(target,sizeof target,"%ld",ncpu-1);
 static const char*keys[]={"mmc","sdhci","wlan","wifi","eth","usb","dwc",NULL};
 int found=0,ok=0;
 char *save=NULL;
 for(char*line=strtok_r(buf,"\n",&save);line;line=strtok_r(NULL,"\n",&save)){
  char low[1024];snprintf(low,sizeof low,"%s",line);
  for(char*q=low;*q;q++)*q=tolower((unsigned char)*q);
  int match=0;for(int i=0;keys[i];i++)if(strstr(low,keys[i]))match=1;
  if(!match)continue;
  char*colon=strchr(line,':');if(!colon)continue;
  int irq=atoi(line);if(irq<=0)continue;
  char path[1400];snprintf(path,sizeof path,"%s/proc/irq/%d/smp_affinity_list",g_root,irq);
  struct stat st;if(stat(path,&st))continue;
  found++;int r=apply_prefixed("irq",path,target);ok+=r;
  char m[900];snprintf(m,sizeof m,"%s [irq] IRQ %d (%s) -> nucleo %s",r?"OK":"FALHA",irq,line,target);logmsg(m);
  if(r)g_action_changed=1;
 }
 if(!found){
  logmsg("[irq] nenhuma IRQ conhecida movivel neste aparelho; indisponivel, nada alterado");
  snprintf(g_action_detail,sizeof g_action_detail,"IRQ indisponivel: nenhuma interrupcao conhecida de SD/rede/USB movivel. Nada alterado.");
  return 0;
 }
 snprintf(g_action_detail,sizeof g_action_detail,"IRQ de SD/rede/USB movidas para o nucleo %s: %d aplicada(s). Restaurar volta.",target,ok);
 return ok;
}
static int g_anim_pref=-1;
static int anim_on_pref(void){
 if(g_anim_pref>=0)return g_anim_pref;
 char p[1400],v[64]="";snprintf(p,sizeof p,"%s/animacao.txt",g_data_dir);
 if(readf(p,v,sizeof v))g_anim_pref=strstr(v,"off")?0:1;
 else g_anim_pref=1;
 return g_anim_pref;
}
static int do_animacao_toggle(void){
 int on=!anim_on_pref();g_anim_pref=on;
 char p[1400];snprintf(p,sizeof p,"%s/animacao.txt",g_data_dir);
 FILE*f=fopen(p,"w");if(f){fprintf(f,"%s\n",on?"on":"off");fflush(f);fsync(fileno(f));fclose(f);}
 g_action_changed=1;
 snprintf(g_action_detail,sizeof g_action_detail,"Animacao do menu %s e preferencia salva. 0%% de FPS em jogo.",on?"ligada":"desligada");
 char m[300];snprintf(m,sizeof m,"[animacao] fundo animado do menu %s",on?"ligado":"desligado");logmsg(m);
 return 1;
}

static int copy_file(const char*src,const char*dst){
 FILE*in=fopen(src,"rb");if(!in)return 0;
 FILE*out=fopen(dst,"wb");if(!out){fclose(in);return 0;}
 char buf[8192];size_t r;int ok=1;
 while((r=fread(buf,1,sizeof buf,in))>0)if(fwrite(buf,1,r,out)!=r){ok=0;break;}
 if(fflush(out))ok=0;
 if(ok)fsync(fileno(out));
 fclose(in);if(fclose(out))ok=0;
 return ok;
}
static int do_backup_config(int restore){
 char dir[1300];snprintf(dir,sizeof dir,"%s/boost-backup",g_data_dir);
 if(!restore)mkdir(dir,0755);
 static const char*files[]={"boost-estado.txt","botoes.txt","musica.txt","volume.txt","idioma.txt","interface.txt",NULL};
 int n=0;
 for(int i=0;files[i];i++){
  char a[1500],b[1500];
  snprintf(a,sizeof a,"%s/%s",g_data_dir,files[i]);
  snprintf(b,sizeof b,"%s/%s",dir,files[i]);
  int r=restore?copy_file(b,a):copy_file(a,b);
  if(r){n++;char m[700];snprintf(m,sizeof m,"[backup] %s %s",restore?"restaurado":"copiado",files[i]);logmsg(m);}
 }
 if(restore)lang_load();
 if(n)g_action_changed=1;
 snprintf(g_action_detail,sizeof g_action_detail,"%s de configuracao do Boost: %d arquivo(s) %s.",restore?"Restauracao":"Backup",n,restore?"restaurado(s)":"copiado(s)");
 if(!n)snprintf(g_action_detail,sizeof g_action_detail,"%s de configuracao: nenhum arquivo encontrado; nada feito.",restore?"Restauracao":"Backup");
 return 1;
}

static int g_music_pref=-1;
static void music_pref_path(char*p,size_t n){snprintf(p,n,"%s/musica.txt",g_data_dir);}
static int music_on_pref(void){
 if(g_music_pref>=0)return g_music_pref;
 char p[1200],v[64]="";
 music_pref_path(p,sizeof p);
 if(readf(p,v,sizeof v))g_music_pref=strstr(v,"off")?0:1;
 else g_music_pref=1;
 return g_music_pref;
}
static int g_music_volume=-1;
static void music_volume_path(char*p,size_t n){snprintf(p,n,"%s/volume.txt",g_data_dir);}
static int music_volume(void){
 if(g_music_volume>=0)return g_music_volume;
 char p[1200],v[64]="";
 music_volume_path(p,sizeof p);
 if(readf(p,v,sizeof v)){g_music_volume=atoi(v);if(g_music_volume<0)g_music_volume=0;if(g_music_volume>100)g_music_volume=100;}
 else g_music_volume=50;
 return g_music_volume;
}
static void music_set_volume(int vol){
 if(vol<0)vol=0;
 if(vol>100)vol=100;
 g_music_volume=vol;
 char p[1200];music_volume_path(p,sizeof p);
 FILE*f=fopen(p,"w");
 if(f){fprintf(f,"%d\n",vol);fflush(f);fsync(fileno(f));fclose(f);}
 char m[400];snprintf(m,sizeof m,"[musica] volume %d%% salvo em %s",vol,p);logmsg(m);
}
static double music_soft_clamp(double s){

 if(s>0.92)s=0.92+(s-0.92)*0.25;
 if(s<-0.92)s=-0.92+(s+0.92)*0.25;
 if(s>1)s=1;
 if(s<-1)s=-1;
 return s;
}
static void music_set_pref(int on){
 g_music_pref=on?1:0;
 char p[1200];music_pref_path(p,sizeof p);
 FILE*f=fopen(p,"w");
 if(f){fprintf(f,"%s\n",on?"on":"off");fflush(f);fsync(fileno(f));fclose(f);}
 char m[400];snprintf(m,sizeof m,"[musica] preferencia salva: %s (%s)",on?"ligada":"desligada",p);logmsg(m);
}
typedef struct{int freq;unsigned short format;unsigned char channels;unsigned char silence;unsigned short samples;unsigned short padding;unsigned size;void (*callback)(void*,unsigned char*,int);void*userdata;} sdl_audio_spec_t;
static unsigned (*p_SDL_OpenAudioDevice)(const char*,int,const sdl_audio_spec_t*,sdl_audio_spec_t*,int);
static void (*p_SDL_PauseAudioDevice)(unsigned,int);
static void (*p_SDL_CloseAudioDevice)(unsigned);
static int (*p_SDL_InitSubSystem)(unsigned);
static const char*(*p_SDL_GetErrorM)(void);
static unsigned g_music_dev=0;
static volatile long long g_music_pos=0;
static volatile int g_music_playing=0;
#define MUSIC_RATE 22050
#define MUSIC_STEP (MUSIC_RATE/4)
static const int g_melody[]={523,659,784,659,880,784,659,587,523,659,784,1047,880,784,659,587,523,659,784,659,880,784,659,587,659,587,523,0,587,0,523,0};
static const int g_bass[]={131,0,196,0,175,0,196,0,131,0,196,0,147,0,196,0,131,0,196,0,175,0,196,0,147,0,131,0,196,0,131,0};
static short*g_custom_music=NULL;
static long long g_custom_frames=0;
static int g_custom_tried=0;
static unsigned rd32le(const unsigned char*b){return b[0]|(b[1]<<8)|(b[2]<<16)|((unsigned)b[3]<<24);}
static unsigned rd16le(const unsigned char*b){return b[0]|(b[1]<<8);}
static void music_load_custom(void){
 if(g_custom_tried)return;
 g_custom_tried=1;
 char path[1200];snprintf(path,sizeof path,"%s/musica.wav",g_data_dir);
 FILE*f=fopen(path,"rb");if(!f)return;
 fseek(f,0,SEEK_END);long sz=ftell(f);fseek(f,0,SEEK_SET);
 if(sz<44||sz>96*1024*1024){fclose(f);logmsg("[musica] musica.wav invalido ou grande demais; usando chiptune");return;}
 unsigned char*buf=malloc(sz);
 if(!buf||fread(buf,1,sz,f)!=(size_t)sz){free(buf);fclose(f);return;}
 fclose(f);
 if(memcmp(buf,"RIFF",4)||memcmp(buf+8,"WAVE",4)){free(buf);logmsg("[musica] musica.wav nao e WAV; usando chiptune");return;}
 int channels=0,rate=0,bits=0;const unsigned char*data=NULL;unsigned dlen=0;
 for(long off=12;off+8<=sz;){
  unsigned clen=rd32le(buf+off+4);
  if(off+8+clen>(unsigned)sz)break;
  if(!memcmp(buf+off,"fmt ",4)&&clen>=16){channels=rd16le(buf+off+10);rate=rd32le(buf+off+12);bits=rd16le(buf+off+22);}
  if(!memcmp(buf+off,"data",4)){data=buf+off+8;dlen=clen;}
  off+=8+clen+(clen&1);
 }
 if(!data||bits!=16||channels<1||channels>2||rate<8000||rate>96000){free(buf);logmsg("[musica] musica.wav precisa ser PCM 16-bit mono/estereo; usando chiptune");return;}
 long long in_frames=dlen/(2*channels);
 long long out_frames=in_frames*(long long)MUSIC_RATE/rate;
 if(out_frames< MUSIC_RATE){free(buf);return;}
 g_custom_music=malloc(out_frames*sizeof(short));
 if(!g_custom_music){free(buf);return;}
 for(long long i=0;i<out_frames;i++){
  long long src=i*(long long)rate/MUSIC_RATE;if(src>=in_frames)src=in_frames-1;
  int v=0;for(int c=0;c<channels;c++){const unsigned char*b=data+(src*channels+c)*2;v+=(short)(b[0]|(b[1]<<8));}
  v/=channels;
  g_custom_music[i]=(short)v;
 }
 g_custom_frames=out_frames;free(buf);
 char m[400];snprintf(m,sizeof m,"[musica] musica.wav personalizada carregada: %lld segundos, loop no menu",g_custom_frames/MUSIC_RATE);logmsg(m);
}
static void music_callback(void*ud,unsigned char*stream,int len){
 (void)ud;
 short*out=(short*)stream;int frames=len/2;
 if(g_custom_music&&g_custom_frames>0){
  double gain=(music_volume()/100.0)*1.65;
  for(int i=0;i<frames;i++){
   double s=(g_custom_music[(g_music_pos++)%g_custom_frames]/32768.0)*gain;
   out[i]=(short)(music_soft_clamp(s)*32767);
  }
  return;
 }
 int total_steps=(int)(sizeof(g_melody)/sizeof(g_melody[0]));
 for(int i=0;i<frames;i++){
  long long pos=g_music_pos++;
  int step=(int)((pos/MUSIC_STEP)%total_steps);
  int in_step=(int)(pos%MUSIC_STEP);
  double env=1.0-(double)in_step/MUSIC_STEP;
  env=env*env;
  double t=(double)pos/MUSIC_RATE;
  double v=0;
  int mf=g_melody[step];
  if(mf>0){
   double ph=fmod(t*mf,1.0);
   double tri=ph<0.5?(ph*4-1):(3-ph*4);
   v+=tri*0.55*env;
   v+=sin(2*3.141592653589793*mf*2*t)*0.12*env;
  }
  int bf=g_bass[step];
  if(bf>0)v+=sin(2*3.141592653589793*bf*t)*0.35*env;
  double s=v*0.92*(music_volume()/100.0);
  s=music_soft_clamp(s);
  out[i]=(short)(s*32767);
 }
}
static int music_start(void){
 music_load_custom();
 if(g_music_dev){p_SDL_PauseAudioDevice(g_music_dev,0);g_music_playing=1;return 1;}
 void*sdl=NULL;
 const char*names[]={"libSDL2-2.0.so.0","libSDL2.so",NULL};
 for(int i=0;names[i]&&!sdl;i++)sdl=dlopen(names[i],RTLD_NOW|RTLD_GLOBAL);
 if(!sdl){char m[500];snprintf(m,sizeof m,"[musica] SDL2 nao encontrado (%s); menu sem musica",dlerror());logmsg(m);return 0;}
 p_SDL_OpenAudioDevice=dlsym(sdl,"SDL_OpenAudioDevice");
 p_SDL_PauseAudioDevice=dlsym(sdl,"SDL_PauseAudioDevice");
 p_SDL_CloseAudioDevice=dlsym(sdl,"SDL_CloseAudioDevice");
 p_SDL_InitSubSystem=dlsym(sdl,"SDL_InitSubSystem");
 p_SDL_GetErrorM=dlsym(sdl,"SDL_GetError");
 if(!p_SDL_OpenAudioDevice||!p_SDL_PauseAudioDevice||!p_SDL_CloseAudioDevice){
  logmsg("[musica] simbolos de audio do SDL incompletos; menu sem musica");
  return 0;
 }
 if(p_SDL_InitSubSystem&&p_SDL_InitSubSystem(0x00000010u)!=0){
  char m[500];snprintf(m,sizeof m,"[musica] SDL_InitSubSystem(AUDIO) falhou: %s; menu sem musica",p_SDL_GetErrorM?p_SDL_GetErrorM():"?");logmsg(m);
  return 0;
 }
 sdl_audio_spec_t want,have;memset(&want,0,sizeof want);memset(&have,0,sizeof have);
 want.freq=MUSIC_RATE;want.format=0x8010;
 want.channels=1;want.samples=1024;want.callback=music_callback;
 g_music_dev=p_SDL_OpenAudioDevice(NULL,0,&want,&have,0);
 if(!g_music_dev){
  char m[500];snprintf(m,sizeof m,"[musica] SDL_OpenAudioDevice falhou: %s; menu sem musica, sem travar",p_SDL_GetErrorM?p_SDL_GetErrorM():"?");logmsg(m);
  return 0;
 }
 p_SDL_PauseAudioDevice(g_music_dev,0);
 g_music_playing=1;
 {char m[300];snprintf(m,sizeof m,"[musica] %s tocando em loop no menu, volume %d%%",g_custom_music?"musica.wav personalizada":"chiptune original",music_volume());logmsg(m);}
 return 1;
}
static void music_pause(int pause){
 if(g_music_dev&&p_SDL_PauseAudioDevice){
  p_SDL_PauseAudioDevice(g_music_dev,pause?1:0);
  g_music_playing=!pause;
  logmsg(pause?"[musica] pausada":"[musica] retomada");
 }
}
static void music_stop(void){
 if(g_music_dev&&p_SDL_CloseAudioDevice){
  p_SDL_CloseAudioDevice(g_music_dev);
  g_music_dev=0;g_music_playing=0;
  logmsg("[musica] parada ao sair");
 }
}
static int do_music_toggle(void){
 int on=!music_on_pref();
 music_set_pref(on);
 if(on){
  if(!music_start()){
   snprintf(g_action_detail,sizeof g_action_detail,"Musica ligada na preferencia, mas o audio falhou neste aparelho; menu continua sem musica. 0%% FPS.");
   return 1;
  }
  snprintf(g_action_detail,sizeof g_action_detail,"Musica do menu LIGADA (%s, volume %d%%). 0%% FPS.",g_custom_music?"musica.wav personalizada em loop":"chiptune original",music_volume());
 }else{
  music_pause(1);
  snprintf(g_action_detail,sizeof g_action_detail,"Musica do menu DESLIGADA e preferencia salva. 0%% FPS.");
 }
 g_action_changed=1;
 return 1;
}

static int restore_cpumax(void){
 char p[1200],line[1400];state_path(p,sizeof p);FILE*f=fopen(p,"r");
 if(!f){logmsg("nada para restaurar");return 0;}
 char keep[64][1400];int nkept=0,ok=0,n=0;
 typedef struct{char minf[1300];char orig_min[64];char maxf[1300];char orig_max[64];int has_min,has_max;} pair_t;
 pair_t pairs[16];memset(pairs,0,sizeof pairs);int npairs=0;
 char orig_lines[32][1400];int norig=0;
 while(fgets(line,sizeof line,f)){
  char orig[1400];snprintf(orig,sizeof orig,"%s",line);
  char*t=strchr(line,'\t');if(!t)continue;*t=0;char*v=t+1;v[strcspn(v,"\r\n")]=0;
  if(strncmp(line,"cpumax:",7)&&strncmp(line,"cpumax-min:",11)){
   if(nkept<64)snprintf(keep[nkept++],1400,"%s",orig);
   continue;
  }
  if(norig<32)snprintf(orig_lines[norig++],1400,"%s",orig);
  n++;
  int is_min=!strncmp(line,"cpumax-min:",11);
  const char*path=line+(is_min?11:7);

  char dir[1300];snprintf(dir,sizeof dir,"%s",path);
  char*slash=strrchr(dir,'/');if(slash)*slash=0;
  int idx=-1;
  for(int i=0;i<npairs;i++){
   char d2[1300];snprintf(d2,sizeof d2,"%s",pairs[i].has_max?pairs[i].maxf:pairs[i].minf);
   char*s2=strrchr(d2,'/');if(s2)*s2=0;
   if(!strcmp(dir,d2)){idx=i;break;}
  }
  if(idx<0&&npairs<16)idx=npairs++;
  if(idx<0)continue;
  if(is_min){snprintf(pairs[idx].minf,sizeof pairs[idx].minf,"%s",path);
             snprintf(pairs[idx].orig_min,sizeof pairs[idx].orig_min,"%s",v);pairs[idx].has_min=1;}
  else{snprintf(pairs[idx].maxf,sizeof pairs[idx].maxf,"%s",path);
       snprintf(pairs[idx].orig_max,sizeof pairs[idx].orig_max,"%s",v);pairs[idx].has_max=1;}
 }
 fclose(f);
 if(!n){logmsg("nada salvo para restaurar neste item");return 0;}
 int cpu_on=group_on("cpu");
 for(int i=0;i<npairs;i++){
  if(!pairs[i].has_max)continue;
  long long orig_max=parse_ll(pairs[i].orig_max);
  long long final_min=cpu_on?orig_max:parse_ll(pairs[i].orig_min);
  char cur_max_s[64]="?",cur_min_s[64]="?";
  readf(pairs[i].maxf,cur_max_s,sizeof cur_max_s);
  if(pairs[i].has_min)readf(pairs[i].minf,cur_min_s,sizeof cur_min_s);
  long long cur_max=parse_ll(cur_max_s);
  int r=1;
  char m[1800];
  if(pairs[i].has_min&&final_min>0){
   char t[64];snprintf(t,sizeof t,"%lld",final_min);
   if(final_min<=cur_max){
    r=writef(pairs[i].minf,t)&&r;
    r=writef(pairs[i].maxf,pairs[i].orig_max)&&r;
   }else{
    r=writef(pairs[i].maxf,pairs[i].orig_max)&&r;
    r=writef(pairs[i].minf,t)&&r;
   }
  }else{
   r=writef(pairs[i].maxf,pairs[i].orig_max);
  }
  char now_max[64]="?",now_min[64]="?";
  readf(pairs[i].maxf,now_max,sizeof now_max);
  if(pairs[i].has_min)readf(pairs[i].minf,now_min,sizeof now_min);
  r=r&&parse_ll(now_max)==orig_max;
  if(pairs[i].has_min&&final_min>0)r=r&&parse_ll(now_min)==final_min;
  snprintf(m,sizeof m,"%s RESTAURAR cpumax %s teto %s -> %s kHz, piso %s -> %s kHz (cpu_performance=%s)%s%s",
    r?"OK":"FALHA",pairs[i].maxf,cur_max_s,now_max,cur_min_s,now_min,cpu_on?"ligado":"desligado",
    r?"":" motivo: ",r?"":g_last_err);
  logmsg(m);
  ok+=r;
  if(!r){
   for(int k=0;k<norig&&nkept<64;k++)snprintf(keep[nkept++],1400,"%s",orig_lines[k]);
   norig=0;
  }
 }
 if(nkept){
  FILE*o=fopen(p,"w");if(o){for(int i=0;i<nkept;i++)fputs(keep[i],o);fflush(o);fsync(fileno(o));fclose(o);}
 }else unlink(p);
 boot_marker_clear_if_no_state();
 return ok;
}

static int restore_gpumax(void){
 char p[1200],line[1400];state_path(p,sizeof p);FILE*f=fopen(p,"r");
 if(!f){logmsg("nada para restaurar");return 0;}
 char keep[1024][1400];int nkept=0,ok=0,n=0;
 typedef struct{char minf[1300];char orig_min[64];char maxf[1300];char orig_max[64];int has_min,has_max;} pair_t;
 pair_t pairs[16];memset(pairs,0,sizeof pairs);int npairs=0;
 char orig_lines[32][1400];int norig=0;
 while(fgets(line,sizeof line,f)){
  char orig[1400];snprintf(orig,sizeof orig,"%s",line);
  char*t=strchr(line,'\t');if(!t)continue;*t=0;char*v=t+1;v[strcspn(v,"\r\n")]=0;
  if(strncmp(line,"gpumax:",7)&&strncmp(line,"gpumax-min:",11)){
   if(nkept<1024)snprintf(keep[nkept++],1400,"%s",orig);
   continue;
  }
  if(norig<32)snprintf(orig_lines[norig++],1400,"%s",orig);
  n++;
  int is_min=!strncmp(line,"gpumax-min:",11);
  const char*path=line+(is_min?11:7);
  char dir[1300];snprintf(dir,sizeof dir,"%s",path);
  char*slash=strrchr(dir,'/');if(slash)*slash=0;
  int idx=-1;
  for(int i=0;i<npairs;i++){
   char d2[1300];snprintf(d2,sizeof d2,"%s",pairs[i].has_max?pairs[i].maxf:pairs[i].minf);
   char*s2=strrchr(d2,'/');if(s2)*s2=0;
   if(!strcmp(dir,d2)){idx=i;break;}
  }
  if(idx<0&&npairs<16)idx=npairs++;
  if(idx<0)continue;
  if(is_min){snprintf(pairs[idx].minf,sizeof pairs[idx].minf,"%s",path);
             snprintf(pairs[idx].orig_min,sizeof pairs[idx].orig_min,"%s",v);pairs[idx].has_min=1;}
  else{snprintf(pairs[idx].maxf,sizeof pairs[idx].maxf,"%s",path);
       snprintf(pairs[idx].orig_max,sizeof pairs[idx].orig_max,"%s",v);pairs[idx].has_max=1;}
 }
 fclose(f);
 if(!n){logmsg("nada salvo para restaurar neste item");return 0;}
 int lock_on=group_on("gpulock");
 for(int i=0;i<npairs;i++){
  if(!pairs[i].has_max)continue;
  long long orig_max=parse_ll(pairs[i].orig_max);
  long long final_min=lock_on?orig_max:parse_ll(pairs[i].orig_min);
  char cur_max_s[64]="?",cur_min_s[64]="?";
  readf(pairs[i].maxf,cur_max_s,sizeof cur_max_s);
  if(pairs[i].has_min)readf(pairs[i].minf,cur_min_s,sizeof cur_min_s);
  long long cur_max=parse_ll(cur_max_s);
  int r=1;char m[1800];
  if(pairs[i].has_min&&final_min>0){
   char t[64];snprintf(t,sizeof t,"%lld",final_min);
   if(final_min<=cur_max){r=writef(pairs[i].minf,t)&&r;r=writef(pairs[i].maxf,pairs[i].orig_max)&&r;}
   else{r=writef(pairs[i].maxf,pairs[i].orig_max)&&r;r=writef(pairs[i].minf,t)&&r;}
  }else r=writef(pairs[i].maxf,pairs[i].orig_max);
  char now_max[64]="?",now_min[64]="?";
  readf(pairs[i].maxf,now_max,sizeof now_max);
  if(pairs[i].has_min)readf(pairs[i].minf,now_min,sizeof now_min);
  r=r&&parse_ll(now_max)==orig_max;
  if(pairs[i].has_min&&final_min>0)r=r&&parse_ll(now_min)==final_min;
  snprintf(m,sizeof m,"%s RESTAURAR gpumax %s teto %s -> %s, piso %s -> %s (gpu_travada=%s)%s%s",
    r?"OK":"FALHA",pairs[i].maxf,cur_max_s,now_max,cur_min_s,now_min,lock_on?"ligada":"desligada",
    r?"":" motivo: ",r?"":g_last_err);
  logmsg(m);ok+=r;
  if(!r){for(int k=0;k<norig&&nkept<1024;k++)snprintf(keep[nkept++],1400,"%s",orig_lines[k]);norig=0;}
 }
 if(nkept){FILE*o=fopen(p,"w");if(o){for(int i=0;i<nkept;i++)fputs(keep[i],o);fflush(o);fsync(fileno(o));fclose(o);}}
 else unlink(p);
 boot_marker_clear_if_no_state();
 return ok;
}
static int restore_group(const char*group){
 char p[1200],line[1400];state_path(p,sizeof p);FILE*f=fopen(p,"r");
 if(!f){logmsg("nada para restaurar");return 0;}
 char keep[1024][1400];int nkept=0,ok=0,n=0;
 while(fgets(line,sizeof line,f)){
  char orig[1400];snprintf(orig,sizeof orig,"%s",line);
  char*t=strchr(line,'\t');if(!t)continue;*t=0;char*v=t+1;v[strcspn(v,"\r\n")]=0;
  if(group&&strcmp(state_group_of(line),group)){
   if(nkept<1024)snprintf(keep[nkept++],1400,"%s",orig);
   continue;
  }
  if(!strncmp(line,"cpumax:",7)||!strncmp(line,"cpumax-min:",11)||
     !strncmp(line,"gpumax:",7)||!strncmp(line,"gpumax-min:",11)){

   if(nkept<1024)snprintf(keep[nkept++],1400,"%s",orig);
   continue;
  }
  n++;g_last_err[0]=0;int r;
  if(!strncmp(line,"service:",8)||!strncmp(line,"serviceextra:",13)){
   const char*u=line+(line[7]==':'?8:13);
   r=!strcmp(u,"none")?1:service_set(u,1);
   char m[500];snprintf(m,sizeof m,"%s RESTAURAR servico %s religado",r?"OK":"FALHA",u);logmsg(m);
  }else if(!strncmp(line,"proc:",5)||!strncmp(line,"procextra:",10)){
   int pid=atoi(line+(line[4]==':'?5:10));
   r=kill(pid,SIGCONT)==0||errno==ESRCH;
   char m[500];snprintf(m,sizeof m,"%s RESTAURAR processo %s pid=%d retomado (SIGCONT)",r?"OK":"FALHA",v,pid);logmsg(m);
  }else if(!strncmp(line,"rede:service:",13)){
   r=service_set(line+13,1);
   char m[500];snprintf(m,sizeof m,"%s RESTAURAR servico %s religado",r?"OK":"FALHA",line+13);logmsg(m);
  }else if(!strncmp(line,"rede:none",9)){
   r=1;logmsg("OK RESTAURAR rede/bt: nada estava bloqueado");
  }else if(!strncmp(line,"rede:",5)){
   r=writef(line+5,v);
   char now[64]="?";readf(line+5,now,sizeof now);r=r&&!strcmp(now,v);
   char m[900];snprintf(m,sizeof m,"%s RESTAURAR rfkill %s = %s (desbloqueado)",r?"OK":"FALHA",line+5,v);logmsg(m);
  }else if(!strncmp(line,"novo:",5)){
   const char*colon=strchr(line+5,':');const char*path=colon?colon+1:line+5;
   char before[512]="?";
   if(!readf(path,before,sizeof before)){r=1;char m[1100];snprintf(m,sizeof m,"OK RESTAURAR novo %s: arquivo nao existe mais; estado fantasma limpo",path);logmsg(m);}
   else if(!strcmp(before,v)){r=1;char m[1100];snprintf(m,sizeof m,"OK RESTAURAR novo %s = %s (ja estava no original)",path,v);logmsg(m);}
   else{r=writef(path,v);char now[512]="?";readf(path,now,sizeof now);r=r&&!strcmp(now,v);char m[1100];snprintf(m,sizeof m,"%s RESTAURAR novo %s = %s (ficou %s)",r?"OK":"FALHA",path,v,now);logmsg(m);}
  }else if(!strncmp(line,"gpulock:",8)){
   r=writef(line+8,v);
   char now[64]="?";readf(line+8,now,sizeof now);r=r&&parse_ll(now)==parse_ll(v);
   char m[900];snprintf(m,sizeof m,"%s RESTAURAR piso GPU %s = %s",r?"OK":"FALHA",line+8,v);logmsg(m);
  }else if(!strncmp(line,"zramextra:",10)){
   const char*path=line+10;
   r=writef(path,v);
   char now[512]="?";readf(path,now,sizeof now);
   if(strstr(path,"comp_algorithm")){char tok[128];scheduler_current(now,tok,sizeof tok);r=r&&!strcmp(tok,v);}
   else r=r&&!strcmp(now,v);
   char m[900];snprintf(m,sizeof m,"%s RESTAURAR zram-extra %s = %s",r?"OK":"FALHA",path,v);logmsg(m);
  }else if(!strncmp(line,"prio:",5)){
   int pid=atoi(line+5);int oldnice=0;unsigned long long oldmask=0;long oldio=-1;
   sscanf(v,"%d:%llx:%ld",&oldnice,&oldmask,&oldio);
   int r1=setpriority(PRIO_PROCESS,pid,oldnice)==0||errno==ESRCH;
   int r2=1;
   if(oldmask){cpu_set_t set;CPU_ZERO(&set);for(int i=0;i<64;i++)if(oldmask&(1ULL<<i))CPU_SET(i,&set);
    r2=sched_setaffinity(pid,sizeof set,&set)==0||errno==ESRCH;}
   int r3=1;
#ifdef SYS_ioprio_set
   if(oldio>=0)r3=syscall(SYS_ioprio_set,1,pid,(int)oldio)==0||errno==ESRCH;
#endif
   r=r1&&r2&&r3;
   char m[700];snprintf(m,sizeof m,"%s RESTAURAR prioridade pid=%d nice=%d afinidade=%llx ionice=%ld",r?"OK":"FALHA",pid,oldnice,oldmask,oldio);logmsg(m);
  }else if(!strncmp(line,"ramauto:",8)||!strncmp(line,"perfil:",7)){
   int is_ram=!strncmp(line,"ramauto:",8);
   int pid=atoi(line+(is_ram?8:7));
   r=kill(pid,SIGTERM)==0||errno==ESRCH;
   char pf[1400];snprintf(pf,sizeof pf,"%s/%s",g_data_dir,is_ram?"boost-ram.pid":"boost-perfil.pid");unlink(pf);
   char m[600];snprintf(m,sizeof m,"%s RESTAURAR %s pid=%d parado",r?"OK":"FALHA",is_ram?"RAM automatica":"perfil global",pid);logmsg(m);
  }else if(!strncmp(line,"resposta:",9)||!strncmp(line,"irq:",4)||!strncmp(line,"extras:",7)||!strncmp(line,"audiobuf:",9)){
   const char*path=line+(!strncmp(line,"resposta:",9)?9:!strncmp(line,"extras:",7)?7:!strncmp(line,"audiobuf:",9)?9:4);
   char before[256]="?";
   if(!readf(path,before,sizeof before)){
    r=1;char m[1000];snprintf(m,sizeof m,"OK RESTAURAR %s: arquivo nao existe mais neste OS; estado fantasma limpo, nada fingido",path);logmsg(m);
   }else if(!strcmp(before,v)||(isdigit((unsigned char)before[0])&&isdigit((unsigned char)v[0])&&parse_ll(before)==parse_ll(v))){
    r=1;char m[1000];snprintf(m,sizeof m,"OK RESTAURAR %s = %s (ja estava no original; estado fantasma limpo)",path,v);logmsg(m);
   }else{
    r=writef(path,v);
    char now[256]="?";readf(path,now,sizeof now);
    r=r&&(!strcmp(now,v)||(isdigit((unsigned char)now[0])&&isdigit((unsigned char)v[0])&&parse_ll(now)==parse_ll(v)));
    char m[1000];snprintf(m,sizeof m,"%s RESTAURAR %s = %s (ficou %s)",r?"OK":"FALHA",path,v,now);logmsg(m);
   }
  }else{
   char before[256]="?";
   if(!readf(line,before,sizeof before)){
    r=1;char m[1000];snprintf(m,sizeof m,"OK RESTAURAR %s: arquivo nao existe mais neste OS; estado fantasma limpo",line);logmsg(m);
    ok+=r;services_cache_clear();continue;
   }
   if(!strcmp(before,v)){
    r=1;char m[1000];snprintf(m,sizeof m,"OK RESTAURAR %s = %s (ja estava no original; estado fantasma limpo)",line,v);logmsg(m);
    ok+=r;services_cache_clear();continue;
   }
   r=writef(line,v);
   char now[256]="?";readf(line,now,sizeof now);

   if(strstr(line,"/queue/scheduler")||strstr(line,"transparent_hugepage")){char cur[128];scheduler_current(now,cur,sizeof cur);r=r&&!strcmp(cur,v);}
   else r=r&&!strcmp(now,v);
  }
  ok+=r;
  if(!r&&nkept<1024)snprintf(keep[nkept++],1400,"%s",orig);
  if(strncmp(line,"service:",8)&&strncmp(line,"proc:",5)&&strncmp(line,"serviceextra:",13)&&
     strncmp(line,"procextra:",10)&&strncmp(line,"rede:",5)&&strncmp(line,"gpulock:",8)&&
     strncmp(line,"zramextra:",10)&&strncmp(line,"prio:",5)&&
     strncmp(line,"ramauto:",8)&&strncmp(line,"perfil:",7)&&
     strncmp(line,"resposta:",9)&&strncmp(line,"irq:",4)&&strncmp(line,"extras:",7)&&strncmp(line,"audiobuf:",9)&&strncmp(line,"novo:",5)){
   char m[1700];snprintf(m,sizeof m,"%s RESTAURAR%s%s %s = %s%s%s",r?"OK":"FALHA",group?" ":"",group?group:"",line,v,r?"":" motivo: ",r?"":g_last_err);logmsg(m);
  }
  services_cache_clear();
 }
 fclose(f);
 if(nkept){
  FILE*o=fopen(p,"w");if(o){for(int i=0;i<nkept;i++)fputs(keep[i],o);fflush(o);fsync(fileno(o));fclose(o);}
 }else unlink(p);
 boot_marker_clear_if_no_state();
 if(group&&!n)logmsg("nada salvo para restaurar neste item");
 return ok;
}
static int restore_group_prio(void){return restore_group("prio");}
static int restore_group_rede(void){return restore_group("rede");}
static int restore_group_brilho(void){return restore_group("brilho");}
static int restore_group_zramextra(void){return restore_group("zramextra");}
static int restore_group_jogoextra(void){return restore_group("jogoextra");}
static int restore_group_gpulock(void){return restore_group("gpulock");}
static int restore_group_ramauto(void){return restore_group("ramauto");}
static int restore_group_perfil(void){int ok=restore_group("perfil");ok+=restore_group("prio");return ok;}
static int restore_group_irq(void){return restore_group("irq");}
static int restore_group_cpunodorme(void){return restore_group("cpunodorme");}
static int restore_group_resposta(void){return restore_group("resposta");}
static int restore_group_audiobuf(void){return restore_group("audiobuf");}
static int restore_group_extras(void){return restore_group("extras");}
static int g_restore_incomplete=0;
static int g_danger_session=0;
static void stop_daemon_pidfile(const char*name,const char*label){
 char pf[1400],buf[64]="";snprintf(pf,sizeof pf,"%s/%s",g_data_dir,name);
 if(readf(pf,buf,sizeof buf)&&atoi(buf)>1){
  int pid=atoi(buf);int r=kill(pid,SIGTERM)==0||errno==ESRCH;
  char m[600];snprintf(m,sizeof m,"%s DESLIGAR BOOSTER: %s pid=%d parado pelo arquivo pid",r?"OK":"FALHA",label,pid);logmsg(m);
 }
 unlink(pf);
}
static int do_restore(void){

 int had=state_line_count();
 logmsg("[desligar] DESLIGAR BOOSTER (RESTAURAR TUDO) iniciado: desligando todos os itens do Booster");
 int ok=restore_group("novo");
 ok+=restore_group("ramauto");
 ok+=restore_group("perfil");
 stop_daemon_pidfile("boost-ram.pid","RAM automatica");
 stop_daemon_pidfile("boost-perfil.pid","perfil global");
 ok+=restore_group("audiobuf");
 ok+=restore_group("extras");
 ok+=restore_group("resposta");
 ok+=restore_group("irq");
 ok+=restore_group("cpunodorme");
 ok+=restore_group("prio");
 ok+=restore_group("rede");
 ok+=restore_group("brilho");
 ok+=restore_group("zramextra");
 ok+=restore_group("jogoextra");
 ok+=restore_group("jogo");
 ok+=restore_group("gpulock");
 ok+=restore_group("gpu");
 ok+=restore_gpumax();
 ok+=restore_group("cpu");
 ok+=restore_cpumax();
 ok+=restore_group("mem");
 ok+=restore_group("io");
 ok+=restore_group(NULL);
 if(state_any()){
  logmsg("[desligar] segunda passada para residuos restantes");
  ok+=restore_group("audiobuf");
  ok+=restore_cpumax();
  ok+=restore_gpumax();
  ok+=restore_group(NULL);
 }
 int left=state_line_count();
 g_restore_incomplete=left>0;
 if(!left){
  char bp[1200];boot_marker_path(bp,sizeof bp);unlink(bp);
  g_danger_session=0;
  if(had)g_action_changed=1;
  snprintf(g_action_detail,sizeof g_action_detail,"DESLIGAR BOOSTER concluido: tudo restaurado/desligado, menu volta tudo [OFF]. Musica/volume/animacao mantidos. Sair normal continua sem restaurar.");
  logmsg("[desligar] DESLIGAR BOOSTER concluido: nenhum estado restante, menu tudo [OFF]");
  return ok>0?ok:1;
 }
 snprintf(g_action_detail,sizeof g_action_detail,"DESLIGAR BOOSTER restaurou em parte: %d linha(s) de estado nao voltaram (veja boost.log). Nao fingimos [OFF]; tente de novo ou reinicie o aparelho.",left);
 {char m[500];snprintf(m,sizeof m,"[desligar] DESLIGAR BOOSTER em parte: %d linha(s) restantes no estado",left);logmsg(m);}
 return ok;
}

static void model(char*out,size_t n);
static void safe_exit_cleanup(const char*how){
 char kept[1024]="";int kany=0;
 struct{const char*group;const char*label;} keep[]={
  {"cpu","CPU performance"},{"cpumax","desbloquear CPU MAX"},
  {"gpu","GPU performance"},{"gpumax","desbloquear GPU MAX"},
  {"gpulock","GPU travada"},{"mem","memoria/zram + cache"},
  {"io","disco/IO + writeback"},{"jogo","modo jogo"},
  {"jogoextra","modo jogo extra"},{"rede","rede/BT"},
  {"brilho","brilho economia"},{"zramextra","zram extra"},
  {"prio","prioridade/afinidade"},{"ramauto","RAM automatica"},
  {"resposta","resposta tela/som/ctrl"},{"cpunodorme","CPU sem dormir"},
  {"irq","IRQ nos nucleos certos"},{"perfil","perfil global"},{"extras","extras leves"},{"audiobuf","audio buffer"}};
 for(int i=0;i<20;i++)if(group_on(keep[i].group)){
  if(kany)strncat(kept,", ",sizeof kept-strlen(kept)-1);
  strncat(kept,keep[i].label,sizeof kept-strlen(kept)-1);kany=1;
 }
 char path[1200];snprintf(path,sizeof path,"%s/RELATORIO.txt",g_data_dir);
 FILE*f=fopen(path,"a");
 if(f){
  char md[256];model(md,sizeof md);
  time_t t=time(NULL);struct tm tmv;localtime_r(&t,&tmv);char when[64];
  strftime(when,sizeof when,"%Y-%m-%d %H:%M:%S",&tmv);
  fprintf(f,"BOOSTER PORTS / EMULADORES VERSAO ESTAVEL V1.0 - YUKI BITS\nQuando: %s\nAparelho: %s\nAcao: SAIDA (%s)\n",when,md,how);
  fprintf(f,"Restaurado ao sair: NADA. O que voce ligou fica ligado para o jogo ate usar DESLIGAR BOOSTER (RESTAURAR TUDO) ou reiniciar.\n");
  fprintf(f,"Itens MANTIDOS ligados: %s\n",kany?kept:"nenhum estava ligado");
  fprintf(f,"Cuidado: ative opcoes medias e perigosas UMA POR VEZ, saia, teste no jogo/emulador e so depois ative outra. Nao ative tudo de uma vez e saia.\n");
  fprintf(f,"Tela limpa de preto e video SDL encerrado na ordem certa para nao deixar tela cinza.\n----------------------------------------\n");
  fflush(f);fsync(fileno(f));fclose(f);
 }
 {char m[1200];snprintf(m,sizeof m,"[saida] %s: NADA restaurado ao sair; itens mantidos ligados para o jogo=%s; limpando tela e fechando video",how,kany?kept:"nenhum");logmsg(m);}
 music_stop();
 video_shutdown();
}
static void model(char*out,size_t n){char p[1200];snprintf(p,sizeof p,"%s/proc/device-tree/model",g_root);if(!readf(p,out,n))snprintf(out,n,"APARELHO DESCONHECIDO");for(char*s=out;*s;s++)if((unsigned char)*s<32)*s=' ';}

static long long highest_freq(const char*s);
static void first_glob_val(const char*pat,char*out,size_t n);

typedef struct{char model[256],family[128],soc[128],os[128],confidence[32],kernel[128];long ram_mb;long long cpu_table_max_khz;} detect_t;
static detect_t g_detect;static int g_detect_done=0;
static void lower_copy(char*dst,size_t n,const char*src){size_t i=0;for(;src[i]&&i+1<n;i++)dst[i]=tolower((unsigned char)src[i]);dst[i]=0;}
static int contains_ci(const char*hay,const char*needle){char h[4096],n[256];lower_copy(h,sizeof h,hay);lower_copy(n,sizeof n,needle);return strstr(h,n)!=NULL;}
static int root_exists(const char*rel){char p[1400];snprintf(p,sizeof p,"%s%s",g_root,rel);struct stat st;return stat(p,&st)==0;}
static const detect_t*detect_device(void){
 if(g_detect_done)return &g_detect;
 g_detect_done=1;memset(&g_detect,0,sizeof g_detect);
 model(g_detect.model,sizeof g_detect.model);
 char compat[1024]="",cpuinfo[4096]="",osrel[4096]="",host[256]="",path[1400];
 snprintf(path,sizeof path,"%s/proc/device-tree/compatible",g_root);readf(path,compat,sizeof compat);
 for(char*q=compat;*q;q++)if((unsigned char)*q<32)*q=' ';
 snprintf(path,sizeof path,"%s/proc/cpuinfo",g_root);readf(path,cpuinfo,sizeof cpuinfo);
 snprintf(path,sizeof path,"%s/etc/os-release",g_root);readf(path,osrel,sizeof osrel);
 snprintf(path,sizeof path,"%s/etc/hostname",g_root);readf(path,host,sizeof host);
 struct utsname un;if(!uname(&un))snprintf(g_detect.kernel,sizeof g_detect.kernel,"%s %s",un.sysname,un.release);
 char mem[4096]="";snprintf(path,sizeof path,"%s/proc/meminfo",g_root);readf(path,mem,sizeof mem);
 char*mt=strstr(mem,"MemTotal:");g_detect.ram_mb=mt?strtol(mt+9,NULL,10)/1024:0;
 char freq[1024]="";first_glob_val("/sys/devices/system/cpu/cpu*/cpufreq/scaling_available_frequencies",freq,sizeof freq);
 g_detect.cpu_table_max_khz=highest_freq(freq);
 char all[8192];snprintf(all,sizeof all,"%s %s %s",g_detect.model,compat,cpuinfo);
 int conf=0;
 if(contains_ci(all,"h700")||contains_ci(all,"sun50i")||contains_ci(all,"rg35xx")||contains_ci(all,"anbernic")){
  snprintf(g_detect.soc,sizeof g_detect.soc,"Allwinner H700");
  snprintf(g_detect.family,sizeof g_detect.family,"%s",contains_ci(all,"rg35xx-plus")||contains_ci(all,"rg35xx plus")?"Anbernic RG35XX-Plus (H700)":"Anbernic H700 (RG35XX familia)");conf=3;
 }else if(contains_ci(all,"rk3326")||contains_ci(all,"r36s")||contains_ci(all,"y3506")||contains_ci(all,"rockchip")){
  snprintf(g_detect.soc,sizeof g_detect.soc,"Rockchip RK3326");
  if(contains_ci(all,"y3506"))snprintf(g_detect.family,sizeof g_detect.family,"R36S Y3506 (RK3326)");
  else if(g_detect.cpu_table_max_khz>0&&g_detect.cpu_table_max_khz<=1296000)snprintf(g_detect.family,sizeof g_detect.family,"R36S RK3326 clone/tabela curta (max %lld MHz)",(g_detect.cpu_table_max_khz+500)/1000);
  else{snprintf(g_detect.family,sizeof g_detect.family,"R36S RK3326 (original/generico)");conf=3;}
 }else if(contains_ci(all,"rk3566")){snprintf(g_detect.soc,sizeof g_detect.soc,"Rockchip RK3566");snprintf(g_detect.family,sizeof g_detect.family,"RK3566 generico");conf=2;}
 else if(contains_ci(all,"rk3399")){snprintf(g_detect.soc,sizeof g_detect.soc,"Rockchip RK3399");snprintf(g_detect.family,sizeof g_detect.family,"RK3399 generico");conf=2;}
 else{snprintf(g_detect.soc,sizeof g_detect.soc,"SoC desconhecido");snprintf(g_detect.family,sizeof g_detect.family,"Aparelho generico/desconhecido");conf=1;}
 char osall[8192];snprintf(osall,sizeof osall,"%s %s",osrel,host);
 struct{const char*name;const char*key;const char*marker;} oses[]={
  {"Knulli","knulli","/userdata/system/knulli.conf"},{"muOS","muos","/opt/muos"},{"ArkOS","arkos","/usr/local/bin/arkos"},
  {"dArkOS","darkos","/usr/local/bin/darkos"},{"ROCKNIX","rocknix","/usr/share/rocknix"},{"JELOS","jelos","/usr/share/jelos"},
  {"AmberELEC","amberelec","/usr/share/amberelec"},{NULL,NULL,NULL}};
 snprintf(g_detect.os,sizeof g_detect.os,"OS desconhecido");

 if(contains_ci(osall,"darkos")||root_exists("/usr/local/bin/darkos"))snprintf(g_detect.os,sizeof g_detect.os,"dArkOS");
 else for(int i=0;oses[i].name;i++)if(contains_ci(osall,oses[i].key)||root_exists(oses[i].marker)){snprintf(g_detect.os,sizeof g_detect.os,"%s",oses[i].name);break;}
 if(!strcmp(g_detect.os,"OS desconhecido")&&root_exists("/userdata/roms/ports"))snprintf(g_detect.os,sizeof g_detect.os,"Knulli/Batocera-like (ports em /userdata)");
 else if(!strcmp(g_detect.os,"OS desconhecido")&&root_exists("/roms/ports"))snprintf(g_detect.os,sizeof g_detect.os,"ArkOS/dArkOS-like (ports em /roms)");
 int osknown=strcmp(g_detect.os,"OS desconhecido")!=0;
 snprintf(g_detect.confidence,sizeof g_detect.confidence,"%s",(conf>=3&&osknown)?"alta":(conf>=2||osknown)?"media":"baixa");
 char m[1200];snprintf(m,sizeof m,"[detect] aparelho=%s familia=%s soc=%s os=%s confianca=%s kernel=%s ram=%ldMB cpu_tabela_max=%lldMHz (somente leitura; sem DTB/kernel/mount/voltagem; Syncthing nunca pausado)",
  g_detect.model,g_detect.family,g_detect.soc,g_detect.os,g_detect.confidence,g_detect.kernel,g_detect.ram_mb,(g_detect.cpu_table_max_khz+500)/1000);logmsg(m);
 return &g_detect;
}
static void detect_line(char*out,size_t n){const detect_t*d=detect_device();snprintf(out,n,"Familia: %s | SoC: %s | OS: %s | confianca: %s | kernel: %s | RAM: %ld MB",d->family,d->soc,d->os,d->confidence,d->kernel,d->ram_mb);}
static void first_glob_val(const char*pat,char*out,size_t n){char full[1200];snprintf(full,sizeof full,"%s%s",g_root,pat);glob_t g;snprintf(out,n,"-");if(!glob(full,0,NULL,&g)){if(g.gl_pathc)readf(g.gl_pathv[0],out,n);globfree(&g);}}
static long memavail_kb(void){char p[1200],buf[4096];snprintf(p,sizeof p,"%s/proc/meminfo",g_root);if(!readf(p,buf,sizeof buf))return 0;char*s=strstr(buf,"MemAvailable:");return s?strtol(s+13,NULL,10):0;}
static int boost_on(void){char p[1200];state_path(p,sizeof p);struct stat st;return stat(p,&st)==0&&st.st_size>0;}
typedef struct{
 char cpu[64],gpu[64],gpufreq[256],swap[64];
 char cpufreq[256],cpu_avail_freq[1024],cpu_note[512];
 long long cpu_cur_khz,cpu_min_khz,cpu_max_khz,cpu_avail_max_khz;
 char gpu_avail_gov[256],gpu_avail_freq[1024],gpu_note[512];
 long long gpu_cur_hz,gpu_min_hz,gpu_max_hz,gpu_avail_max_hz;
 int gpu_has_performance,gpu_at_max;
 long mem_mb;
 char zram[384],swapinfo[160],dirty[256],io[512],thermal[384],vfs[64];
 char services[256],maxmap[64],pagecluster[64],watermark[160],gov_note[640],cpu_avail_gov[256];
} snap_t;
static void snapshot(snap_t*sn){
 memset(sn,0,sizeof *sn);
 first_glob_val("/sys/devices/system/cpu/cpu*/cpufreq/scaling_governor",sn->cpu,sizeof sn->cpu);
 first_glob_val("/sys/devices/system/cpu/cpu*/cpufreq/scaling_available_governors",sn->cpu_avail_gov,sizeof sn->cpu_avail_gov);
 first_glob_val("/sys/devices/system/cpu/cpu*/cpufreq/scaling_available_frequencies",sn->cpu_avail_freq,sizeof sn->cpu_avail_freq);
 {char cu[64],mn[64],mx[64],ci[64];
  first_glob_val("/sys/devices/system/cpu/cpu*/cpufreq/scaling_cur_freq",cu,sizeof cu);
  first_glob_val("/sys/devices/system/cpu/cpu*/cpufreq/scaling_min_freq",mn,sizeof mn);
  first_glob_val("/sys/devices/system/cpu/cpu*/cpufreq/scaling_max_freq",mx,sizeof mx);
  first_glob_val("/sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq",ci,sizeof ci);
  sn->cpu_cur_khz=parse_ll(cu);sn->cpu_min_khz=parse_ll(mn);sn->cpu_max_khz=parse_ll(mx);
  long long am=highest_freq(sn->cpu_avail_freq);
  sn->cpu_avail_max_khz=am>0?am:parse_ll(ci);
  snprintf(sn->cpufreq,sizeof sn->cpufreq,"atual %lld MHz (min %lld / max %lld / maior disponivel %lld MHz)",
    (sn->cpu_cur_khz+500)/1000,(sn->cpu_min_khz+500)/1000,(sn->cpu_max_khz+500)/1000,(sn->cpu_avail_max_khz+500)/1000);
  if(sn->cpu_avail_max_khz>0&&sn->cpu_avail_max_khz<=1296000)
   snprintf(sn->cpu_note,sizeof sn->cpu_note,
    "tabela da CPU so vai ate %lld MHz; 1512 MHz exige DTB/kernel com esse passo - nao forcado",
    (sn->cpu_avail_max_khz+500)/1000);
  else if(sn->cpu_max_khz>0&&sn->cpu_avail_max_khz>sn->cpu_max_khz)
   snprintf(sn->cpu_note,sizeof sn->cpu_note,
    "teto atual do sistema %lld MHz respeitado por CPU PERFORMANCE; tabela lista ate %lld MHz (DESBLOQUEAR CPU MAX, opcional com aviso, libera esse passo)",
    (sn->cpu_max_khz+500)/1000,(sn->cpu_avail_max_khz+500)/1000);
  else if(sn->cpu_avail_max_khz>=1512000)
   snprintf(sn->cpu_note,sizeof sn->cpu_note,
    "teto atual ja e o maior passo da tabela (%lld MHz); nada para desbloquear",
    (sn->cpu_avail_max_khz+500)/1000);
  else
   snprintf(sn->cpu_note,sizeof sn->cpu_note,"maior frequencia disponivel da CPU: %lld MHz",
    (sn->cpu_avail_max_khz+500)/1000);
 }
 first_glob_val("/sys/class/devfreq/*gpu*/governor",sn->gpu,sizeof sn->gpu);
 first_glob_val("/sys/class/devfreq/*gpu*/available_governors",sn->gpu_avail_gov,sizeof sn->gpu_avail_gov);
 first_glob_val("/sys/class/devfreq/*gpu*/available_frequencies",sn->gpu_avail_freq,sizeof sn->gpu_avail_freq);
 char cu[64],mn[64],mx[64];
 first_glob_val("/sys/class/devfreq/*gpu*/cur_freq",cu,sizeof cu);
 first_glob_val("/sys/class/devfreq/*gpu*/min_freq",mn,sizeof mn);
 first_glob_val("/sys/class/devfreq/*gpu*/max_freq",mx,sizeof mx);
 sn->gpu_cur_hz=parse_ll(cu);sn->gpu_min_hz=parse_ll(mn);sn->gpu_max_hz=parse_ll(mx);
 sn->gpu_avail_max_hz=highest_freq(sn->gpu_avail_freq);
 long long target=sn->gpu_max_hz>0?sn->gpu_max_hz:sn->gpu_avail_max_hz;
 sn->gpu_has_performance=strstr(sn->gpu_avail_gov,"performance")!=NULL;
 sn->gpu_at_max=target>0&&sn->gpu_min_hz>=target;
 char cur_s[64],min_s[64],max_s[64],avail_max_s[64];
 fmt_mhz(cur_s,sizeof cur_s,sn->gpu_cur_hz);fmt_mhz(min_s,sizeof min_s,sn->gpu_min_hz);
 fmt_mhz(max_s,sizeof max_s,sn->gpu_max_hz);fmt_mhz(avail_max_s,sizeof avail_max_s,sn->gpu_avail_max_hz);
 snprintf(sn->gpufreq,sizeof sn->gpufreq,"atual %s (min %s / max %s / maior disponivel %s)",
          cur_s,min_s,max_s,avail_max_s);
 if(!sn->gpu_has_performance&&sn->gpu_at_max&&target>0&&sn->gpu_cur_hz>=target)
  snprintf(sn->gpu_note,sizeof sn->gpu_note,
   "governor performance nao disponivel neste aparelho (disponiveis: %s); GPU ja em %s, maior frequencia disponivel",
   sn->gpu_avail_gov,cur_s);
 else if(!sn->gpu_has_performance&&sn->gpu_at_max)
  snprintf(sn->gpu_note,sizeof sn->gpu_note,
   "governor performance nao disponivel neste aparelho (disponiveis: %s); piso da GPU travado em %s, maior frequencia disponivel",
   sn->gpu_avail_gov,min_s);
 else if(!sn->gpu_has_performance)
  snprintf(sn->gpu_note,sizeof sn->gpu_note,
   "governor performance nao disponivel neste aparelho (disponiveis: %s); maior frequencia disponivel: %s",
   sn->gpu_avail_gov,avail_max_s);
 else if(sn->gpu_at_max)
  snprintf(sn->gpu_note,sizeof sn->gpu_note,"GPU ja em %s, maior frequencia disponivel",cur_s);
 else
  snprintf(sn->gpu_note,sizeof sn->gpu_note,"maior frequencia disponivel da GPU: %s",avail_max_s);
 char pp[1200];snprintf(pp,sizeof pp,"%s/proc/sys/vm/swappiness",g_root);
 if(!readf(pp,sn->swap,sizeof sn->swap))snprintf(sn->swap,sizeof sn->swap,"-");
 sn->mem_mb=memavail_kb()/1024;
 {char pp[1200];snprintf(pp,sizeof pp,"%s/proc/sys/vm/vfs_cache_pressure",g_root);if(!readf(pp,sn->vfs,sizeof sn->vfs))snprintf(sn->vfs,sizeof sn->vfs,"-");}
 snprintf(sn->swapinfo,sizeof sn->swapinfo,"total %ld MB / livre %ld MB",meminfo_kb("SwapTotal:")/1024,meminfo_kb("SwapFree:")/1024);
 {
  char full[1200];snprintf(full,sizeof full,"%s/sys/block/zram*",g_root);glob_t g;snprintf(sn->zram,sizeof sn->zram,"ausente");
  if(!glob(full,0,NULL,&g)&&g.gl_pathc){
   char path[1400],disksize[64]="?",used[64]="?",algo[256]="?";
   snprintf(path,sizeof path,"%s/disksize",g.gl_pathv[0]);readf(path,disksize,sizeof disksize);
   snprintf(path,sizeof path,"%s/mem_used_total",g.gl_pathv[0]);readf(path,used,sizeof used);
   snprintf(path,sizeof path,"%s/comp_algorithm",g.gl_pathv[0]);readf(path,algo,sizeof algo);
   char curalgo[128];scheduler_current(algo,curalgo,sizeof curalgo);
   snprintf(sn->zram,sizeof sn->zram,"%s tamanho %lld MB, uso %lld MB, algoritmo %s",
     strrchr(g.gl_pathv[0],'/')?strrchr(g.gl_pathv[0],'/')+1:"zram",
     parse_ll(disksize)/1048576,parse_ll(used)/1048576,curalgo);
  }
  globfree(&g);
 }
 {char a[64]="?",b[64]="?",c[64]="?",d[64]="?",pp[1200];
  snprintf(pp,sizeof pp,"%s/proc/sys/vm/dirty_background_ratio",g_root);readf(pp,a,sizeof a);
  snprintf(pp,sizeof pp,"%s/proc/sys/vm/dirty_ratio",g_root);readf(pp,b,sizeof b);
  snprintf(pp,sizeof pp,"%s/proc/sys/vm/dirty_writeback_centisecs",g_root);readf(pp,c,sizeof c);
  snprintf(pp,sizeof pp,"%s/proc/sys/vm/dirty_expire_centisecs",g_root);readf(pp,d,sizeof d);
  snprintf(sn->dirty,sizeof sn->dirty,"background %s%% / teto %s%% / writeback %s cs / expire %s cs",a,b,c,d);}
 {
  snprintf(sn->io,sizeof sn->io,"nao informado");
  static const char*pats[]={"/sys/block/mmcblk*","/sys/block/sd*","/sys/block/nvme*n*",NULL};
  for(int i=0;pats[i]&&!strcmp(sn->io,"nao informado");i++){
   char full[1200];snprintf(full,sizeof full,"%s%s",g_root,pats[i]);glob_t g;
   if(glob(full,0,NULL,&g))continue;
   for(size_t j=0;j<g.gl_pathc;j++){
    const char*base=strrchr(g.gl_pathv[j],'/');base=base?base+1:g.gl_pathv[j];
    if(strchr(base,'p')&&strstr(base,"mmcblk"))continue;
    char path[1400],buf[512]="?",cur[128]="?",ra[64]="?";
    snprintf(path,sizeof path,"%s/queue/scheduler",g.gl_pathv[j]);readf(path,buf,sizeof buf);scheduler_current(buf,cur,sizeof cur);
    snprintf(path,sizeof path,"%s/queue/read_ahead_kb",g.gl_pathv[j]);readf(path,ra,sizeof ra);
    snprintf(sn->io,sizeof sn->io,"%s scheduler %s, readahead %s KB",base,cur,ra);
    break;
   }
   globfree(&g);
  }
 }
 {
  char full[1200];snprintf(full,sizeof full,"%s/sys/class/thermal/thermal_zone*",g_root);glob_t g;
  long long best=-1;char besttype[128]="?";
  if(!glob(full,0,NULL,&g)){
   for(size_t j=0;j<g.gl_pathc;j++){
    char path[1400],temp[64]="?",type[128]="?";
    snprintf(path,sizeof path,"%s/temp",g.gl_pathv[j]);if(!readf(path,temp,sizeof temp))continue;
    long long v=parse_ll(temp);if(v>1000)v/=1000;
    if(v>best){best=v;snprintf(path,sizeof path,"%s/type",g.gl_pathv[j]);readf(path,type,sizeof type);snprintf(besttype,sizeof besttype,"%s",type);}
   }
   globfree(&g);
  }
  if(best>=0)snprintf(sn->thermal,sizeof sn->thermal,"%lld C (%s)%s",best,besttype,best>=75?" - QUENTE: desempenho pode cair por protecao":"");
  else snprintf(sn->thermal,sizeof sn->thermal,"nao informado");
 }
 services_active_str(sn->services,sizeof sn->services);
 {char pp[1200];
  snprintf(pp,sizeof pp,"%s/proc/sys/vm/max_map_count",g_root);if(!readf(pp,sn->maxmap,sizeof sn->maxmap))snprintf(sn->maxmap,sizeof sn->maxmap,"-");
  snprintf(pp,sizeof pp,"%s/proc/sys/vm/page-cluster",g_root);if(!readf(pp,sn->pagecluster,sizeof sn->pagecluster))snprintf(sn->pagecluster,sizeof sn->pagecluster,"-");
  char a[64]="?",b[64]="?";
  snprintf(pp,sizeof pp,"%s/proc/sys/vm/watermark_scale_factor",g_root);readf(pp,a,sizeof a);
  snprintf(pp,sizeof pp,"%s/proc/sys/vm/watermark_boost_factor",g_root);readf(pp,b,sizeof b);
  snprintf(sn->watermark,sizeof sn->watermark,"scale %s / boost %s",a,b);}
 {

  int cpu_ok=!strcmp(sn->cpu,"performance");
  int gpu_ok=!strcmp(sn->gpu,"performance")||sn->gpu_at_max;
  if(cpu_ok&&gpu_ok)
   snprintf(sn->gov_note,sizeof sn->gov_note,"CPU em performance e GPU em performance ou no teto conhecido");
  else
   snprintf(sn->gov_note,sizeof sn->gov_note,
    "%s%s%s - se o sistema voltar ao modo economico ao abrir o jogo, reaplique CPU e confira aqui",
    cpu_ok?"":"CPU NAO esta em performance (atual: ",cpu_ok?"":sn->cpu,cpu_ok?"":")");
  if(!gpu_ok){
   char extra[256];snprintf(extra,sizeof extra,"%sGPU NAO esta em performance nem no teto (atual: %s)",
     cpu_ok?"":"; ",sn->gpu);
   strncat(sn->gov_note,extra,sizeof sn->gov_note-strlen(sn->gov_note)-1);
  }
 }
}
static void monitor_log(const char*tag){
 snap_t sn;snapshot(&sn);
 char m[1600];
 snprintf(m,sizeof m,"[monitor] %s temp=%s cpu=%s %s gpu=%s %s mem_livre=%ldMB servicos=%s governor: %s",
  tag,sn.thermal,sn.cpu,sn.cpufreq,sn.gpu,sn.gpufreq,sn.mem_mb,sn.services,sn.gov_note);
 logmsg(m);
 {long long tc=parse_ll(sn.thermal);
  if(tc>=70){char w[400];snprintf(w,sizeof w,"[inteligencia][termica] AVISO %lld C: calor pode derrubar FPS; limite do OS nao alterado e clock nao baixado sem voce escolher",tc);logmsg(w);}}
 {double psi=psi_mem_avg10();
  char w[500];snprintf(w,sizeof w,"[estabilidade] temp=%s RAM_livre=%ldMB PSI_memoria=%s swap_usado=%d%% SD_leitura=%s",
   sn.thermal,sn.mem_mb,psi>=0?"medido":"indisponivel",swap_used_pct(),g_sd_read_mbs>0?"medida":"nao medida");
  if(psi>=0){char p2[128];snprintf(p2,sizeof p2," PSI_avg10=%.2f",psi);strncat(w,p2,sizeof w-strlen(w)-1);}
  logmsg(w);}
}
static int do_monitor_live(void){
 int samples=5;const char*e=getenv("BOOST_MONITOR_SAMPLES");
 if(e&&atoi(e)>=1&&atoi(e)<=30)samples=atoi(e);
 char rp[1200];snprintf(rp,sizeof rp,"%s/RELATORIO.txt",g_data_dir);
 FILE*rf=fopen(rp,"a");
 if(rf){
  char md[256];model(md,sizeof md);
  time_t tt=time(NULL);struct tm tmv;localtime_r(&tt,&tmv);char when[64];
  strftime(when,sizeof when,"%Y-%m-%d %H:%M:%S",&tmv);
  fprintf(rf,"BOOSTER PORTS / EMULADORES VERSAO ESTAVEL V1.0 - YUKI BITS\nQuando: %s\nAparelho: %s\nAcao: MONITOR AO VIVO (%d amostras)\n",when,md,samples);
 }
 for(int i=0;i<samples;i++){
  snap_t sn;snapshot(&sn);
  char m[1400];
  snprintf(m,sizeof m,"[monitor-ao-vivo] amostra %d/%d temp=%s cpu=%s %s gpu=%s %s mem_livre=%ldMB servicos=%s",
   i+1,samples,sn.thermal,sn.cpu,sn.cpufreq,sn.gpu,sn.gpufreq,sn.mem_mb,sn.services);
  logmsg(m);
  if(rf)fprintf(rf,"Amostra %d: temp %s | CPU %s %s | GPU %s %s | memoria livre %ld MB | servicos %s\n",
   i+1,sn.thermal,sn.cpu,sn.cpufreq,sn.gpu,sn.gpufreq,sn.mem_mb,sn.services);
  if(i+1<samples){struct timespec ts={1,0};nanosleep(&ts,NULL);}
 }
 if(rf){fprintf(rf,"Monitor e somente leitura: nenhum ajuste alterado, ganho 0%%.\n----------------------------------------\n");fflush(rf);fsync(fileno(rf));fclose(rf);}
 snprintf(g_action_detail,sizeof g_action_detail,"Monitor ao vivo: %d amostras gravadas no RELATORIO.txt. Nenhum ajuste alterado, 0%% FPS.",samples);
 return 1;
}
static int do_temp_monitor(void){
 snap_t sn;snapshot(&sn);
 char trips[700]="";int ntrips=0;
 char full[1200];snprintf(full,sizeof full,"%s/sys/class/thermal/thermal_zone*",g_root);
 glob_t g;
 if(!glob(full,0,NULL,&g)){
  for(size_t i=0;i<g.gl_pathc&&ntrips<6;i++){
   for(int t=0;t<4;t++){
    char path[1400],v[64]="";
    snprintf(path,sizeof path,"%s/trip_point_%d_temp",g.gl_pathv[i],t);
    if(!readf(path,v,sizeof v))continue;
    long long tv=parse_ll(v);if(tv>1000)tv/=1000;
    char piece[80];snprintf(piece,sizeof piece,"%s%lldC",ntrips?", ":"",tv);
    strncat(trips,piece,sizeof trips-strlen(trips)-1);ntrips++;
   }
  }
  globfree(&g);
 }
 char m[1200];
 snprintf(m,sizeof m,"[temperatura] atual=%s trip_points=[%s] (somente leitura; limite termico NAO alterado)",sn.thermal,ntrips?trips:"nao informados");logmsg(m);
 {long long tc=parse_ll(sn.thermal);
  if(tc>=70)snprintf(g_action_detail,sizeof g_action_detail,"AVISO: temperatura alta (%s). Trip points: %s. Limite nao alterado; deixe esfriar. 0%% FPS.",sn.thermal,ntrips?trips:"nao informados");
  else snprintf(g_action_detail,sizeof g_action_detail,"Temperatura: %s%s. Trip points: %s. Limite termico nao alterado, 0%% FPS.",sn.thermal,tc>=60?" (morno, fique de olho)":"",ntrips?trips:"nao informados");}
 return 1;
}
static char g_last_result[160]="SEM ALTERACAO";
static void write_report(const char*action,const snap_t*before,const snap_t*after,int ok){
 char path[1200];snprintf(path,sizeof path,"%s/RELATORIO.txt",g_data_dir);
 FILE*f=fopen(path,"a");if(!f)return;
 char m[256];model(m,sizeof m);
 time_t t=time(NULL);struct tm tmv;localtime_r(&t,&tmv);char when[64];
 strftime(when,sizeof when,"%Y-%m-%d %H:%M:%S",&tmv);
 int changed=strcmp(before->cpu,after->cpu)||strcmp(before->cpufreq,after->cpufreq)||strcmp(before->gpu,after->gpu)||
             strcmp(before->gpufreq,after->gpufreq)||strcmp(before->swap,after->swap)||
             strcmp(before->vfs,after->vfs)||strcmp(before->dirty,after->dirty)||strcmp(before->io,after->io)||
             strcmp(before->services,after->services)||strcmp(before->maxmap,after->maxmap)||
             strcmp(before->pagecluster,after->pagecluster)||strcmp(before->watermark,after->watermark)||
             g_action_changed;
 int gpu_action=strstr(action,"GPU")||strstr(action,"BOOST")||!strcmp(action,"gpu")||!strcmp(action,"all");
 int mem_action=strstr(action,"MEMORIA")||strstr(action,"BOOST")||!strcmp(action,"mem")||!strcmp(action,"all");
 int restore_action=strstr(action,"RESTAURAR")||strstr(action,"DESLIGAR")||strstr(action,"desligar")||strstr(action,"restaurar")||!strcmp(action,"restore");
 if(!ok)snprintf(g_last_result,sizeof g_last_result,"NAO APLICOU (veja boost.log)");
 else if(!changed&&mem_action)
  snprintf(g_last_result,sizeof g_last_result,"SEM ALTERACAO NOS VALORES (ja estava assim; cache limpo)");
 else if(!changed)
  snprintf(g_last_result,sizeof g_last_result,"SEM ALTERACAO (ja estava assim)");
 else if(restore_action&&g_restore_incomplete)
  snprintf(g_last_result,sizeof g_last_result,"RESTAUROU EM PARTE (residuo no estado; veja boost.log)");
 else if(restore_action)
  snprintf(g_last_result,sizeof g_last_result,"DESLIGOU O BOOSTER / RESTAUROU OS VALORES SALVOS");
 else if(gpu_action&&!after->gpu_has_performance&&!after->gpu_at_max)
  snprintf(g_last_result,sizeof g_last_result,"APLICOU EM PARTE (GPU sem governor performance e abaixo do maximo conhecido)");
 else if(gpu_action&&!after->gpu_has_performance&&after->gpu_at_max)
  snprintf(g_last_result,sizeof g_last_result,"APLICOU O QUE DAVA (GPU ja estava no maximo; sem governor performance)");
 else
  snprintf(g_last_result,sizeof g_last_result,"APLICOU MUDANCAS");
 fprintf(f,"BOOSTER PORTS / EMULADORES VERSAO ESTAVEL V1.0 - YUKI BITS\n");
 fprintf(f,"Quando: %s\nAparelho: %s\n",when,m);{char dl[700];detect_line(dl,sizeof dl);fprintf(f,"%s\n",dl);}fprintf(f,"Acao: %s\nResultado: %s\n",action,g_last_result);
 if(g_action_detail[0])fprintf(f,"Detalhe da acao: %s\n",g_action_detail);
 fprintf(f,"Inteligencia: %d item(ns) ja otimizado(s), nao reaplicado(s) por cima%s%s\n",
  g_smart_already,g_smart_note[0]?": ":"",g_smart_note);
 if(g_sd_read_mbs>0)fprintf(f,"Leitura SD medida (somente leitura, pode vir do cache): %.1f MB/s; readahead adaptativo aplicado no SD/IO\n",g_sd_read_mbs);
 fprintf(f,"CPU governor: %s -> %s\n",before->cpu,after->cpu);
 fprintf(f,"CPU frequencias disponiveis (kHz): %s\n",after->cpu_avail_freq);
 fprintf(f,"CPU frequencia: %s -> %s\n",before->cpufreq,after->cpufreq);
 fprintf(f,"Detalhe CPU: %s\n",after->cpu_note);
 fprintf(f,"GPU governor: %s -> %s\n",before->gpu,after->gpu);
 fprintf(f,"GPU governors disponiveis: %s\n",after->gpu_avail_gov);
 fprintf(f,"GPU frequencias disponiveis: %s\n",after->gpu_avail_freq);
 fprintf(f,"GPU frequencia: %s -> %s\n",before->gpufreq,after->gpufreq);
 fprintf(f,"Detalhe GPU: %s\n",after->gpu_note);
 fprintf(f,"Swappiness: %s -> %s (adaptativo por RAM livre/zram: com zram 70-100, sem zram 40-60, sem empurrar demais para swap)\n",before->swap,after->swap);
 fprintf(f,"ZRAM: %s -> %s (nao cria nem redimensiona; ZRAM EXTRA so tenta algoritmo)\n",before->zram,after->zram);
 fprintf(f,"Swap: %s -> %s\n",before->swapinfo,after->swapinfo);
 fprintf(f,"VFS cache pressure: %s -> %s\n",before->vfs,after->vfs);
 fprintf(f,"Writeback/dirty: %s -> %s\n",before->dirty,after->dirty);
 fprintf(f,"Disco/IO: %s -> %s\n",before->io,after->io);
 fprintf(f,"Temperatura: %s -> %s (somente leitura; limite termico nao alterado)\n",before->thermal,after->thermal);
 fprintf(f,"Servicos pesados ativos (Samba/filebrowser): %s -> %s (modo jogo para Samba/filebrowser; modo jogo extra so via systemctl e nao toca no Syncthing; restaurar religa)\n",before->services,after->services);
 fprintf(f,"Page-cluster: %s -> %s (0 so com zram; sem zram mantido)\n",before->pagecluster,after->pagecluster);
 fprintf(f,"Watermark: %s -> %s\n",before->watermark,after->watermark);
 fprintf(f,"Max map count: %s -> %s (so sobe, nunca baixa)\n",before->maxmap,after->maxmap);
 fprintf(f,"Conferencia de governor: %s\n",after->gov_note);
 fprintf(f,"CPU governors disponiveis: %s\n",after->cpu_avail_gov);
 fprintf(f,"Prioridade/afinidade: so em emulador/port conhecido ja rodando, pelo item proprio; restaurar volta os originais\n");
 fprintf(f,"CPU/GPU PERFORMANCE respeitam o teto atual. DESBLOQUEAR CPU/GPU MAX sao opcionais, com explicacao/aviso, e so liberam o maior passo ja presente na tabela.\n");
 fprintf(f,"Bloqueados por seguranca: overclock acima da tabela, voltagem e DTB/kernel nao sao escritos. Limite termico nao e subido; temperatura e somente leitura.\n");
 fprintf(f,"Nao existe botao de ativar tudo: ative uma opcao por vez e teste. Os testes FPS sao temporarios e nao substituem ativar manualmente.\n");
 fprintf(f,"Memoria livre: %ld MB -> %ld MB\n",before->mem_mb,after->mem_mb);
 fprintf(f,"Nao promete FPS: se CPU/GPU/disco ja estavam no ajuste, o ganho pode ser zero.\n");
 fprintf(f,"----------------------------------------\n");
 fflush(f);fsync(fileno(f));fclose(f);
 char msg[300];snprintf(msg,sizeof msg,"relatorio antes/depois em RELATORIO.txt (%s: %s)",action,g_last_result);logmsg(msg);
 g_restore_incomplete=0;
}

static int entry_applied(const char*path,const char*orig,int*ambiguous){
 *ambiguous=0;
 char cur[512];
 if(!strncmp(path,"novo:",5)){const char*colon=strchr(path+5,':');const char*real=colon?colon+1:path+5;if(!readf(real,cur,sizeof cur))return 0;return strcmp(cur,orig)!=0;}
 if(!strncmp(path,"cpumax-min:",11))return -2;
 if(!strncmp(path,"cpumax:",7)){
  const char*maxf=path+7;
  if(!readf(maxf,cur,sizeof cur))return 0;
  long long cur_v=parse_ll(cur),orig_v=parse_ll(orig);
  if(cur_v>orig_v)return 1;
  char dir[1300],availf[1400],af[1024]="?";
  snprintf(dir,sizeof dir,"%s",maxf);char*sl=strrchr(dir,'/');if(sl)*sl=0;
  snprintf(availf,sizeof availf,"%s/scaling_available_frequencies",dir);
  readf(availf,af,sizeof af);
  if(orig_v>0&&highest_freq(af)<=orig_v)*ambiguous=1;
  return 0;
 }
 if(!strncmp(path,"service:",8)){
  const char*u=path+8;
  if(!strcmp(u,"none")){
   char list[256];services_active_str(list,sizeof list);
   if(strcmp(list,"nenhum conhecido ativo"))return 0;
   *ambiguous=1;return 0;
  }
  return service_is_active(u)?0:1;
 }
 if(!strncmp(path,"proc:",5)){
  int pid=atoi(path+5);char pp[300],buf[1024];
  snprintf(pp,sizeof pp,"%s/proc/%d/stat",g_root,pid);
  if(!readf(pp,buf,sizeof buf))return 0;
  char*rp=strrchr(buf,')');
  if(!rp||rp[1]!=' '||rp[2]!='T')return 0;
  return 1;
 }
 if(!strncmp(path,"gpumax-min:",11))return -2;
 if(!strncmp(path,"gpumax:",7)){
  const char*maxf=path+7;
  if(!readf(maxf,cur,sizeof cur))return 0;
  long long cur_v=parse_ll(cur),orig_v=parse_ll(orig);
  if(cur_v>orig_v)return 1;
  char dir[1300],availf[1400],af[1024]="?";
  snprintf(dir,sizeof dir,"%s",maxf);char*sl=strrchr(dir,'/');if(sl)*sl=0;
  snprintf(availf,sizeof availf,"%s/available_frequencies",dir);readf(availf,af,sizeof af);
  if(orig_v>0&&highest_freq(af)<=orig_v)*ambiguous=1;
  return 0;
 }
 if(!strncmp(path,"gpulock:",8)){
  const char*minf=path+8;
  if(!readf(minf,cur,sizeof cur))return 0;
  char dir[1300],maxf[1400],availf[1400],mx[64]="?",af[1024]="?";
  snprintf(dir,sizeof dir,"%s",minf);char*sl=strrchr(dir,'/');if(sl)*sl=0;
  snprintf(maxf,sizeof maxf,"%s/max_freq",dir);readf(maxf,mx,sizeof mx);
  snprintf(availf,sizeof availf,"%s/available_frequencies",dir);readf(availf,af,sizeof af);
  long long target=parse_ll(mx)>0?parse_ll(mx):highest_freq(af);
  long long cur_v=parse_ll(cur),orig_v=parse_ll(orig);

  char key[1500],saved_cap[64]="";
  snprintf(key,sizeof key,"gpumax:%s",maxf);
  long long orig_cap=state_lookup(key,saved_cap,sizeof saved_cap)?parse_ll(saved_cap):0;
  if(cur_v>0&&(cur_v>=target||(orig_cap>0&&cur_v>=orig_cap))){
   if(orig_v>=cur_v)*ambiguous=1;
   return 1;
  }
  return 0;
 }
 if(!strncmp(path,"serviceextra:",13)){
  const char*u=path+13;
  if(!strcmp(u,"none")){
   for(int i=0;g_extra_units[i];i++)if(service_is_active(g_extra_units[i]))return 0;
   *ambiguous=1;return 0;
  }
  return service_is_active(u)?0:1;
 }
 if(!strncmp(path,"procextra:",10)){
  int pid=atoi(path+10);char pp[300],buf[1024];
  snprintf(pp,sizeof pp,"%s/proc/%d/stat",g_root,pid);
  if(!readf(pp,buf,sizeof buf))return 0;
  char*rp=strrchr(buf,')');
  if(!rp||rp[1]!=' '||rp[2]!='T')return 0;
  return 1;
 }
 if(!strncmp(path,"rede:service:",13))return service_is_active(path+13)?0:1;
 if(!strncmp(path,"rede:none",9)){
  char full[1200];snprintf(full,sizeof full,"%s/sys/class/rfkill/rfkill*/soft",g_root);
  glob_t gg;int any_unblocked=0;
  if(!glob(full,0,NULL,&gg)){
   for(size_t i=0;i<gg.gl_pathc;i++){char v[64]="";if(readf(gg.gl_pathv[i],v,sizeof v)&&parse_ll(v)==0)any_unblocked=1;}
   globfree(&gg);
  }
  if(any_unblocked)return 0;
  *ambiguous=1;return 0;
 }
 if(!strncmp(path,"rede:",5)){
  if(!readf(path+5,cur,sizeof cur))return 0;
  return parse_ll(cur)==1;
 }
 if(!strncmp(path,"zramextra:",10)){
  const char*pp=path+10;
  if(!readf(pp,cur,sizeof cur))return 0;
  if(strstr(pp,"comp_algorithm")){
   char tok[128];scheduler_current(cur,tok,sizeof tok);
   if(!strcmp(tok,"lz4")||!strcmp(tok,"zstd")){if(!strcmp(orig,tok))*ambiguous=1;return 1;}
   return 0;
  }
  if(!strcmp(cur,"100")){if(!strcmp(orig,"100"))*ambiguous=1;return 1;}
  return 0;
 }
 if(!strncmp(path,"prio:",5)){
  int pid=atoi(path+5);
  char cp[1400],comm[128]="";
  snprintf(cp,sizeof cp,"%s/proc/%d/comm",g_root,pid);
  if(!readf(cp,comm,sizeof comm))return 0;
  comm[strcspn(comm,"\r\n")]=0;
  if(!proc_is_known(comm))return 0;
  errno=0;int nice=getpriority(PRIO_PROCESS,pid);
  if(nice==-1&&errno)return 0;
  int oldnice=0;sscanf(orig,"%d",&oldnice);
  if(nice<oldnice)return 1;
  if(nice==oldnice&&oldnice<0)*ambiguous=1;
  return 0;
 }
 if(!strncmp(path,"ramauto:",8)||!strncmp(path,"perfil:",7)){
  int pid=atoi(path+(!strncmp(path,"ramauto:",8)?8:7));
  return pid>1&&(kill(pid,0)==0||errno==EPERM)?1:0;
 }
 if(!strncmp(path,"resposta:",9)||!strncmp(path,"irq:",4)||!strncmp(path,"extras:",7)||!strncmp(path,"audiobuf:",9)){
  const char*pp=path+(!strncmp(path,"resposta:",9)?9:!strncmp(path,"extras:",7)?7:!strncmp(path,"audiobuf:",9)?9:4);
  if(!readf(pp,cur,sizeof cur))return 0;
  if(strcmp(cur,orig)){if(!strcmp(orig,cur))*ambiguous=1;return 1;}
  *ambiguous=1;return 0;
 }
 if(strstr(path,"/cpuidle/")){
  if(!readf(path,cur,sizeof cur))return 0;
  if(!strcmp(cur,"1")){if(!strcmp(orig,"1"))*ambiguous=1;return 1;}
  return 0;
 }
 if(!readf(path,cur,sizeof cur))return 0;
 if(strstr(path,"scaling_governor")||(strstr(path,"/devfreq/")&&strstr(path,"/governor"))){
  if(!strcmp(orig,"performance"))*ambiguous=1;
  return !strcmp(cur,"performance");
 }
 if(strstr(path,"scaling_min_freq")){
  char dir[1300],maxf[1400],mx[64]="?";
  snprintf(dir,sizeof dir,"%s",path);char*sl=strrchr(dir,'/');if(sl)*sl=0;
  snprintf(maxf,sizeof maxf,"%s/scaling_max_freq",dir);readf(maxf,mx,sizeof mx);
  long long cur_v=parse_ll(cur),orig_v=parse_ll(orig),cap=parse_ll(mx);

  char key[1500],saved_cap[64]="";
  snprintf(key,sizeof key,"cpumax:%s",maxf);
  long long orig_cap=state_lookup(key,saved_cap,sizeof saved_cap)?parse_ll(saved_cap):0;
  if(cur_v>0&&(cur_v==cap||(orig_cap>0&&cur_v==orig_cap))){
   if(cur_v==orig_v)*ambiguous=1;
   return 1;
  }
  return 0;
 }
 if(strstr(path,"/devfreq/")&&strstr(path,"/min_freq")){
  char dir[1300],maxf[1400],availf[1400],mx[64]="?",af[1024]="?";
  snprintf(dir,sizeof dir,"%s",path);char*sl=strrchr(dir,'/');if(sl)*sl=0;
  snprintf(maxf,sizeof maxf,"%s/max_freq",dir);readf(maxf,mx,sizeof mx);
  snprintf(availf,sizeof availf,"%s/available_frequencies",dir);readf(availf,af,sizeof af);
  long long target=parse_ll(mx)>0?parse_ll(mx):highest_freq(af);
  long long cur_v=parse_ll(cur),orig_v=parse_ll(orig);
  if(target>0&&cur_v>=target){if(orig_v>=target)*ambiguous=1;return 1;}
  return 0;
 }
 if(strstr(path,"/queue/scheduler")){
  char tok[128];scheduler_current(cur,tok,sizeof tok);
  int target=!strcmp(tok,"mq-deadline")||!strcmp(tok,"none")||!strcmp(tok,"bfq")||!strcmp(tok,"deadline");
  if(target&&!strcmp(orig,tok))*ambiguous=1;
  return target;
 }
 if(strstr(path,"/backlight/")&&strstr(path,"brightness")){
  long long cur_v=parse_ll(cur),orig_v=parse_ll(orig);
  if(cur_v<orig_v)return 1;
  if(cur_v==orig_v)*ambiguous=1;
  return 0;
 }
 const char*target=NULL;
 if(strstr(path,"swappiness")){
  long long cur_v=parse_ll(cur),orig_v=parse_ll(orig);
  int in_range=has_zram()?(cur_v>=70&&cur_v<=100):(cur_v==40||cur_v==60);
  if(in_range){if(cur_v==orig_v)*ambiguous=1;return 1;}
  return 0;
 }
 else if(strstr(path,"vfs_cache_pressure"))target="50";
 else if(strstr(path,"page-cluster"))target=has_zram()?"0":NULL;
 else if(strstr(path,"watermark_scale_factor"))target="125";
 else if(strstr(path,"watermark_boost_factor"))target="0";
 else if(strstr(path,"dirty_background_ratio"))target="5";
 else if(strstr(path,"dirty_ratio"))target="15";
 else if(strstr(path,"dirty_writeback_centisecs"))target="500";
 else if(strstr(path,"dirty_expire_centisecs"))target="3000";
 else if(strstr(path,"/queue/read_ahead_kb")){
  long long cur_v=parse_ll(cur),orig_v=parse_ll(orig);
  if(cur_v==512||cur_v==1024||cur_v==2048){if(cur_v==orig_v)*ambiguous=1;return 1;}
  return 0;
 }
 else if(strstr(path,"compaction_proactiveness"))target="40";
 else if(strstr(path,"extra_free_kbytes"))target="8192";
 else if(strstr(path,"/queue/nr_requests"))target="256";
 else if(strstr(path,"/queue/iostats")||strstr(path,"/queue/add_random"))target="0";
 else if(strstr(path,"/queue/rq_affinity"))target="1";
 else if(strstr(path,"polling_interval"))target="10";
 else if(strstr(path,"upthreshold"))target="65";
 else if(strstr(path,"downdifferential"))target="10";
 else if(strstr(path,"transparent_hugepage/enabled")){
  char tok[128];scheduler_current(cur,tok,sizeof tok);
  if(!strcmp(tok,"madvise")){if(!strcmp(orig,tok))*ambiguous=1;return 1;}
  return 0;
 }
 else if(strstr(path,"transparent_hugepage/defrag")){
  char tok[128];scheduler_current(cur,tok,sizeof tok);
  if(!strcmp(tok,"defer+madvise")){if(!strcmp(orig,tok))*ambiguous=1;return 1;}
  return 0;
 }
 else if(strstr(path,"min_free_kbytes")){
  if(parse_ll(cur)>=8192){if(parse_ll(orig)>=parse_ll(cur))*ambiguous=1;return 1;}
  return 0;
 }
 else if(strstr(path,"max_map_count")){
  if(parse_ll(cur)>=262144){if(parse_ll(orig)>=262144)*ambiguous=1;return 1;}
  return 0;
 }
 if(target){
  if(!strcmp(cur,target)){if(!strcmp(orig,target))*ambiguous=1;return 1;}
  return 0;
 }
 return -1;
}
static void reconcile_state(void){
 char p[1200],line[1400];state_path(p,sizeof p);
 FILE*f=fopen(p,"r");if(!f){boot_marker_clear_if_no_state();return;}
 char lines[1024][1400];int nlines=0;
 while(nlines<1024&&fgets(line,sizeof line,f))snprintf(lines[nlines++],1400,"%s",line);
 fclose(f);
 if(!nlines){unlink(p);boot_marker_clear_if_no_state();return;}
 char boot_now[128]="",boot_saved[128]="";
 int have_now=current_boot_id(boot_now,sizeof boot_now);
 char bp[1200];boot_marker_path(bp,sizeof bp);
 int have_saved=readf(bp,boot_saved,sizeof boot_saved)&&boot_saved[0];
 int rebooted=have_now&&have_saved&&strcmp(boot_now,boot_saved);
 int legacy=!have_saved;

 int cpumax_keep=1,gpumax_keep=1;
 if(!rebooted){
  for(int i=0;i<nlines;i++){
   char tmp[1400];snprintf(tmp,sizeof tmp,"%s",lines[i]);
   char*t=strchr(tmp,'\t');if(!t)continue;*t=0;char*v=t+1;v[strcspn(v,"\r\n")]=0;
   if(!strncmp(tmp,"cpumax:",7)){
    int amb=0;int applied=entry_applied(tmp,v,&amb);
    cpumax_keep=applied>0||(amb&&!legacy);
   }
   if(!strncmp(tmp,"gpumax:",7)){
    int amb=0;int applied=entry_applied(tmp,v,&amb);
    gpumax_keep=applied>0||(amb&&!legacy);
   }
  }
 }
 if(rebooted){
  for(int i=0;i<nlines;i++){
   char tmp[1400];snprintf(tmp,sizeof tmp,"%s",lines[i]);char*t=strchr(tmp,'\t');if(!t)continue;*t=0;char*v=t+1;v[strcspn(v,"\r\n")]=0;
   if(!strncmp(tmp,"rede:",5)&&strncmp(tmp,"rede:service:",13)&&strncmp(tmp,"rede:none",9)){
    int r=writef(tmp+5,v);char m[1000];snprintf(m,sizeof m,"[reconciliar] reinicio: rfkill %s desbloqueado para %s (%s), excecao systemd tratada na abertura",tmp+5,v,r?"OK":"FALHA");logmsg(m);
   }
  }
 }
 char keep[1024][1400];int nkept=0,cleared=0;
 char cleared_groups[256]="";
 for(int i=0;i<nlines;i++){
  char tmp[1400];snprintf(tmp,sizeof tmp,"%s",lines[i]);
  char*t=strchr(tmp,'\t');
  if(!t)continue;
  *t=0;char*v=t+1;v[strcspn(v,"\r\n")]=0;
  int keep_line;
  const char*reason="";
  if(rebooted){keep_line=0;reason="aparelho reiniciou; ajuste temporario nao existe mais";}
  else if(!strncmp(tmp,"cpumax-min:",11)){keep_line=cpumax_keep;reason="desbloqueio nao esta aplicado";}
  else if(!strncmp(tmp,"gpumax-min:",11)){keep_line=gpumax_keep;reason="desbloqueio GPU nao esta aplicado";}
  else{
   int amb=0;int applied=entry_applied(tmp,v,&amb);
   if(applied>0&&!(amb&&legacy))keep_line=1;
   else if(applied<0)keep_line=1;
   else{keep_line=0;reason=amb?"valor ja era o alvo antes e depois (estado antigo sem prova de aplicacao)":"valor real nao esta aplicado";}
  }
  if(keep_line){if(nkept<1024)snprintf(keep[nkept++],1400,"%s",lines[i]);}
  else{
   cleared++;
   const char*g=state_group_of(tmp);
   if(!strstr(cleared_groups,g)){
    if(cleared_groups[0])strncat(cleared_groups,", ",sizeof cleared_groups-strlen(cleared_groups)-1);
    strncat(cleared_groups,g,sizeof cleared_groups-strlen(cleared_groups)-1);
   }
   char m[1900];
   snprintf(m,sizeof m,"[reconciliar] removendo estado fantasma %s (original salvo: %s): %s",tmp,v,reason);
   logmsg(m);
  }
 }
 if(!cleared){
  if(legacy&&have_now)boot_marker_save();
  logmsg("[reconciliar] estado salvo confere com os valores reais; itens [ON] continuam aplicados");
  return;
 }
 if(nkept){
  FILE*o=fopen(p,"w");
  if(o){for(int i=0;i<nkept;i++)fputs(keep[i],o);fflush(o);fsync(fileno(o));fclose(o);}
  if(have_now)boot_marker_save();
 }else{
  unlink(p);boot_marker_clear_if_no_state();
 }
 snap_t sn;snapshot(&sn);
 char m[1200];
 snprintf(m,sizeof m,"[reconciliar] %d linha(s) de estado fantasma removidas (grupos: %s); menu agora mostra o estado real. CPU=%s %s GPU=%s %s servicos=%s",
  cleared,cleared_groups,sn.cpu,sn.cpufreq,sn.gpu,sn.gpufreq,sn.services);
 logmsg(m);

 char rp[1200];snprintf(rp,sizeof rp,"%s/RELATORIO.txt",g_data_dir);
 FILE*rf=fopen(rp,"a");
 if(rf){
  char md[256];model(md,sizeof md);
  time_t tt=time(NULL);struct tm tmv;localtime_r(&tt,&tmv);char when[64];
  strftime(when,sizeof when,"%Y-%m-%d %H:%M:%S",&tmv);
  fprintf(rf,"BOOSTER PORTS / EMULADORES VERSAO ESTAVEL V1.0 - YUKI BITS\n");
  fprintf(rf,"Quando: %s\nAparelho: %s\n",when,md);
  fprintf(rf,"Acao: RECONCILIACAO AO ABRIR (%s)\n",rebooted?"REINICIO DETECTADO":"ESTADO ANTIGO CONFERIDO");
  fprintf(rf,"Resultado: %d item(ns) fantasma removidos (grupos: %s); menu mostra o estado real, sem [ON] falso\n",cleared,cleared_groups);
  fprintf(rf,"CPU governor: %s\nCPU frequencia: %s\n",sn.cpu,sn.cpufreq);
  fprintf(rf,"GPU governor: %s\nGPU frequencia: %s\n",sn.gpu,sn.gpufreq);
  fprintf(rf,"Servicos pesados ativos (Samba/filebrowser): %s\n",sn.services);
  fprintf(rf,"Os ajustes do Boost sao temporarios e somem ao reiniciar. Para ligar de novo, escolha o item no menu; os originais serao salvos a partir dos valores atuais.\n");
  fprintf(rf,"----------------------------------------\n");
  fflush(rf);fsync(fileno(rf));fclose(rf);
 }
 snprintf(g_msg,sizeof g_msg,"%s: ITENS FANTASMA LIMPOS - MENU NO ESTADO REAL",
  rebooted?"REINICIO DETECTADO":"ESTADO CONFERIDO");
}

static int do_preset(int level);
static int preset0(void){return do_preset(0);} static int preset1(void){return do_preset(1);} static int preset2(void){return do_preset(2);} static int preset3(void){return do_preset(3);}
static double g_bench_before_fps=0,g_bench_after_fps=0;
static double g_bench_before_ms=0,g_bench_after_ms=0;
static double g_bench_before_min_ms=0,g_bench_before_max_ms=0,g_bench_after_min_ms=0,g_bench_after_max_ms=0;
static long g_bench_before_over167=0,g_bench_before_frames=0,g_bench_after_over167=0,g_bench_after_frames=0;
static char g_bench_before_mon[640]="",g_bench_after_mon[640]="",g_bench_final_mon[640]="";
static char g_bench_applied[4096]="",g_bench_skipped[4096]="",g_bench_restored[4096]="",g_bench_final[1024]="";
static void bench_append(char*buf,size_t n,const char*text){
 size_t used=strlen(buf);
 if(used+2>=n)return;
 snprintf(buf+used,n-used,"%s%s",used?"; ":"",text);
}
static int bench_detail_unavailable(const char*d){
 if(strstr(d,"ja otimizado")||strstr(d,"ja estava")||strstr(d,"ja ligado"))return 0;
 static const char*phrases[]={"nenhum","nenhuma","sem rfkill","nada aplicado","nada bloqueado","nada alterado","indisponivel","recusou","nem lz4","nenhum devfreq",NULL};
 for(int i=0;phrases[i];i++)if(strstr(d,phrases[i]))return 1;
 return 0;
}
typedef int (*bench_fn_t)(void);
static void bench_step(const char*name,const char*group,bench_fn_t fn,int apply){
 char entry[700];
 if(!apply){
  snprintf(entry,sizeof entry,"%s: pulado (BOOST_BENCH_NOAPPLY, so medicao)",name);
  bench_append(g_bench_skipped,sizeof g_bench_skipped,entry);
  char m[800];snprintf(m,sizeof m,"[fps] %s",entry);logmsg(m);
  return;
 }
 g_action_detail[0]=0;g_action_changed=0;
 {char m[400];snprintf(m,sizeof m,"[fps] ativando %s...",name);logmsg(m);}
 int r=fn();
 const char*detail=g_action_detail[0]?g_action_detail:(r>0?"ativado/confirmado":"falhou sem detalhe; veja boost.log");
 if(r<=0){
  snprintf(entry,sizeof entry,"%s: FALHA/pulado - %s",name,detail);
  bench_append(g_bench_skipped,sizeof g_bench_skipped,entry);
 }else if(bench_detail_unavailable(detail)){
  snprintf(entry,sizeof entry,"%s: pulado/indisponivel - %s",name,detail);
  bench_append(g_bench_skipped,sizeof g_bench_skipped,entry);
 }else{
  snprintf(entry,sizeof entry,"%s: %s",name,detail);
  bench_append(g_bench_applied,sizeof g_bench_applied,entry);
 }
 {char m[900];snprintf(m,sizeof m,"[fps] %s (retorno=%d grupo=%s %s)",entry,r,group?group:"-",group&&group_on(group)?"[ON]":"[OFF]");logmsg(m);}
}
static void bench_restore_step(const char*name,const char*group,bench_fn_t fn){
 char entry[500];
 if(!group_on(group)){
  snprintf(entry,sizeof entry,"%s: nao estava ligado",name);
  bench_append(g_bench_restored,sizeof g_bench_restored,entry);
  char m[600];snprintf(m,sizeof m,"[fps] restaurar %s",entry);logmsg(m);
  return;
 }
 {char m[400];snprintf(m,sizeof m,"[fps] restaurando pesado %s...",name);logmsg(m);}
 int r=fn();
 int still=group_on(group);
 snprintf(entry,sizeof entry,"%s: %s",name,still?"FALHA ao restaurar (estado mantido para tentar de novo)":"restaurado");
 bench_append(g_bench_restored,sizeof g_bench_restored,entry);
 {char m[700];snprintf(m,sizeof m,"[fps] %s (retorno=%d)",entry,r);logmsg(m);}
}
static void bench_restore_heavy_and_safe(void){

 bench_restore_step("AUDIO BUFFER MENOR","audiobuf",restore_group_audiobuf);
 bench_restore_step("EXTRAS LEVES GLOBAIS","extras",restore_group_extras);
 bench_restore_step("PERFIL GLOBAL","perfil",restore_group_perfil);
 bench_restore_step("RAM AUTOMATICA","ramauto",restore_group_ramauto);
 bench_restore_step("IRQ NOS NUCLEOS CERTOS","irq",restore_group_irq);
 bench_restore_step("CPU SEM DORMIR","cpunodorme",restore_group_cpunodorme);
 bench_restore_step("RESPOSTA TELA/SOM/CTRL","resposta",restore_group_resposta);
 bench_restore_step("PRIORIDADE/AFINIDADE","prio",restore_group_prio);
 bench_restore_step("REDE/BT MODO JOGO","rede",restore_group_rede);
 bench_restore_step("BRILHO ECONOMIA","brilho",restore_group_brilho);
 bench_restore_step("ZRAM EXTRA","zramextra",restore_group_zramextra);
 bench_restore_step("MODO JOGO EXTRA","jogoextra",restore_group_jogoextra);
 bench_restore_step("GPU TRAVADA NO MAX","gpulock",restore_group_gpulock);
 bench_restore_step("DESBLOQUEAR GPU MAX","gpumax",restore_gpumax);
 bench_restore_step("DESBLOQUEAR CPU MAX","cpumax",restore_cpumax);
 logmsg("[fps] pesados restaurados; religando so o conjunto seguro do teste (CPU, GPU, memoria, disco/IO, modo jogo)");
 struct{const char*name;bench_fn_t fn;} safe[]={
  {"CPU PERFORMANCE",do_cpu},{"GPU PERFORMANCE",do_gpu},
  {"MEMORIA/ZRAM + CACHE",do_mem},{"DISCO/IO + WRITEBACK",do_io},
  {"MODO JOGO",do_jogo},{NULL,NULL}};
 for(int i=0;safe[i].name;i++){
  if(!strcmp(safe[i].name,"MODO JOGO")&&group_on("jogo")){
   bench_append(g_bench_final,sizeof g_bench_final,"MODO JOGO (ja ligado)");
   logmsg("[fps] final seguro: MODO JOGO ja estava ligado; nao reaplica para nao duplicar estado");
   continue;
  }
  g_action_detail[0]=0;g_action_changed=0;
  int r=safe[i].fn();
  char entry[300];snprintf(entry,sizeof entry,"%s%s",safe[i].name,r>0?"":" (falha; veja boost.log)");
  bench_append(g_bench_final,sizeof g_bench_final,entry);
  char m[500];snprintf(m,sizeof m,"[fps] final seguro: %s retorno=%d",entry,r);logmsg(m);
 }
}
static double now_s(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec/1e9;}
static volatile double g_bench_sink;
static long long bench_temp_c(void){snap_t sn;snapshot(&sn);return parse_ll(sn.thermal);}
static int bench_thermal_limit(void){const char*e=getenv("BOOST_THERMAL_LIMIT");int v=e?atoi(e):75;if(v<40)v=40;if(v>90)v=90;return v;}
static double bench_phase(const char*label,int dur_ms,double*out_ms){
 double t_end=now_s()+dur_ms/1000.0;
 double warm_end=now_s()+0.3;
 long frames=0,over167=0;double work=0,min_ms=1e9,max_ms=0;
 int tick=0;
 while(now_s()<t_end){
  double f0=now_s();

  double acc=0;
  for(int i=0;i<60000;i++){double x=(i+tick)*0.001;acc+=sin(x)*cos(x*1.7)+sqrt(x+1.0);}
  g_bench_sink=acc;
  p_glViewport(0,0,g_w,g_h);p_glClearColor(0.02f,0.02f,0.08f,1);p_glClear(GL_COLOR_BUFFER_BIT_);
  p_glEnable(GL_BLEND_);p_glBlendFunc(GL_SRC_ALPHA_,GL_ONE_MINUS_SRC_ALPHA_);
  p_glUseProgram(g_prog);
  for(int i=0;i<140;i++){
   float x=(float)((i*67+tick*3)%(g_w-120));
   float y=(float)((i*41+tick*2)%(g_h-120));
   draw_quad(x,y,120,120,0.2f+0.6f*((i%5)/4.0f),0.5f,0.9f-0.5f*((i%3)/2.0f),0.35f,0);
  }
  draw_quad(24,20,g_w-48,232,0.03f,0.045f,0.09f,0.97f,0);
  if(g_logo_tex)draw_quad(g_w/2-70,300,140,76,1,1,1,0.8f,1);
  {char bt[80];snprintf(bt,sizeof bt,"%s FPS %s",T("TESTE","TEST","PRUEBA","ТЕСТ"),bench_mode_name());draw_text_centered(34,bt,5.6f,1,1,1);}
  draw_text_centered(80,label,4.5f,0.35f,0.95f,0.5f);
  draw_text_centered(116,T("MEDINDO...","MEASURING...","MIDIENDO...","ЗАМЕР..."),3.5f,0.8f,0.85f,0.9f);
  {char bt[120];snprintf(bt,sizeof bt,"%s: %s %s",T("DEPOIS","AFTER","DESPUES","ПОСЛЕ"),T("MODO","MODE","MODO","РЕЖИМ"),bench_mode_name());draw_text_centered(140,bt,2.75f,1,0.85f,0.35f);}
  draw_text_centered(166,T("CENA DO APP, NAO DE UM JOGO","APP SCENE, NOT A GAME","ESCENA DEL APP, NO UN JUEGO","СЦЕНА ПРИЛОЖЕНИЯ, НЕ ИГРА"),2.75f,0.8f,0.85f,0.9f);
  draw_text_centered(192,T("OS PESADOS VOLTAM AO FIM DO TESTE","HEAVY SETTINGS RETURN AFTER TEST","LOS PESADOS VUELVEN AL FIN","ТЯЖЁЛЫЕ НАСТРОЙКИ ВЕРНУТСЯ ПОСЛЕ ТЕСТА"),2.75f,0.55f,0.98f,0.65f);
  draw_text_centered(216,T("TRAVA TERMICA: 75 C","THERMAL LIMIT: 75 C","LIMITE TERMICO: 75 C","ТЕПЛОВОЙ ЛИМИТ: 75 C"),2.75f,0.8f,0.85f,0.9f);
  p_glFinish();
  double f1=now_s();
  if(f1>warm_end){double ms=(f1-f0)*1000.0;frames++;work+=f1-f0;
   if(ms<min_ms)min_ms=ms;if(ms>max_ms)max_ms=ms;if(ms>16.7)over167++;}
  if(tick%30==29){long long tc=bench_temp_c();int lim=bench_thermal_limit();if(tc>=lim){g_bench_thermal_abort=1;char m[300];snprintf(m,sizeof m,"[fps][termica] TRAVA TERMICA: %lld C >= limite seguro %d C; abortando fase, pesados serao restaurados. Limite termico do OS nao alterado.",tc,lim);logmsg(m);break;}}
  video_swap();
  tick++;
 }
 double avg_ms=frames?work/frames*1000.0:0;
 if(out_ms)*out_ms=avg_ms;
 if(label&&strstr(label,"ANTES")){g_bench_before_min_ms=frames?min_ms:0;g_bench_before_max_ms=max_ms;g_bench_before_over167=over167;g_bench_before_frames=frames;}
 else{g_bench_after_min_ms=frames?min_ms:0;g_bench_after_max_ms=max_ms;g_bench_after_over167=over167;g_bench_after_frames=frames;}
 {char m[500];snprintf(m,sizeof m,"[estabilidade] variacao da fase: quadros=%ld medio=%.2fms min=%.2fms max=%.2fms acima_16_7ms=%ld (%.1f%%); sem promessa de 60 cravado, o jogo manda no teto",
   frames,avg_ms,frames?min_ms:0,max_ms,over167,frames?over167*100.0/frames:0);logmsg(m);}
 return avg_ms>0?1000.0/avg_ms:0;
}
static void write_bench_report(void){
 char path[1200];snprintf(path,sizeof path,"%s/RELATORIO.txt",g_data_dir);
 FILE*f=fopen(path,"a");if(!f)return;
 char md[256];model(md,sizeof md);
 time_t t=time(NULL);struct tm tmv;localtime_r(&t,&tmv);char when[64];
 strftime(when,sizeof when,"%Y-%m-%d %H:%M:%S",&tmv);
 double gain=g_bench_before_fps>0?(g_bench_after_fps-g_bench_before_fps)/g_bench_before_fps*100.0:0;
 fprintf(f,"BOOSTER PORTS / EMULADORES VERSAO ESTAVEL V1.0 - YUKI BITS\n");
 fprintf(f,"Quando: %s\nAparelho: %s\n",when,md);{char dl[700];detect_line(dl,sizeof dl);fprintf(f,"%s\n",dl);}fprintf(f,"Acao: TESTE FPS %s (ANTES/DEPOIS)\n",bench_mode_name());
 fprintf(f,"Cena de teste do proprio Booster Ports / Emuladores V1.0 (mesma cena nas duas fases; nao e FPS de um jogo especifico)\n");
 fprintf(f,"TESTE FOCADO NO MODO %s: fase DEPOIS ativa somente o desempenho daquele grupo/modo.\n",bench_mode_name());
 fprintf(f,"Antes (tudo restaurado): %.1f FPS potencial (%.2f ms por quadro)\n",g_bench_before_fps,g_bench_before_ms);
 fprintf(f,"Depois (modo %s): %.1f FPS potencial (%.2f ms por quadro)\n",bench_mode_name(),g_bench_after_fps,g_bench_after_ms);
 fprintf(f,"Ganho: %+.1f%%\n",gain);
 fprintf(f,"Variacao antes: quadros=%ld min=%.2fms max=%.2fms acima de 16,7ms=%ld (%.1f%%)\n",
  g_bench_before_frames,g_bench_before_min_ms,g_bench_before_max_ms,g_bench_before_over167,
  g_bench_before_frames?g_bench_before_over167*100.0/g_bench_before_frames:0);
 fprintf(f,"Variacao depois: quadros=%ld min=%.2fms max=%.2fms acima de 16,7ms=%ld (%.1f%%)\n",
  g_bench_after_frames,g_bench_after_min_ms,g_bench_after_max_ms,g_bench_after_over167,
  g_bench_after_frames?g_bench_after_over167*100.0/g_bench_after_frames:0);
 fprintf(f,"Estabilidade: frame pacing sem forcar vsync desconhecido, histerese de governor, IRQ longe dos nucleos do jogo e PSI de memoria no log. Sem promessa de 60 cravado: o teto e do jogo/aparelho.\n");
 fprintf(f,"FPS potencial = tempo de trabalho CPU+GPU sem esperar a tela (a tela trava em 60 FPS; quadro abaixo de 16,7 ms segura 60 num jogo)\n");
 fprintf(f,"Se o aparelho ja estava no maximo, ganho perto de zero e o esperado. Em emulador/jogo o ganho pode variar; o teste pratico confirma.\n");
 fprintf(f,"Trava termica: limite seguro %d C (nunca sobe limite do OS); abortou=%s\n",bench_thermal_limit(),g_bench_thermal_abort?"SIM - pesados restaurados":"nao");
 fprintf(f,"Ativados na fase DEPOIS: %s\n",g_bench_applied[0]?g_bench_applied:"nenhum");
 fprintf(f,"Ja otimizados (nao reaplicados por cima): %d%s%s\n",g_smart_already,g_smart_note[0]?": ":"",g_smart_note);
 {snap_t sn;snapshot(&sn);fprintf(f,"RAM livre no fim do teste: %ld MB | Temperatura: %s\n",sn.mem_mb,sn.thermal);}
 if(g_sd_read_mbs>0)fprintf(f,"Leitura SD medida (somente leitura): %.1f MB/s\n",g_sd_read_mbs);
 fprintf(f,"Pulados/indisponiveis/falhas: %s\n",g_bench_skipped[0]?g_bench_skipped:"nenhum");
 fprintf(f,"Nao aplicados de proposito: LIMPAR SHADERS/TEMP, backup, monitor, musica (pausada) e bloqueados overclock/voltagem/DTB.\n");
 fprintf(f,"Monitor antes: %s\nMonitor depois (%s): %s\nMonitor final: %s\n",g_bench_before_mon,bench_mode_name(),g_bench_after_mon,g_bench_final_mon);
 fprintf(f,"Pesados restaurados ao terminar: %s\n",g_bench_restored[0]?g_bench_restored:"nenhum");
 fprintf(f,"Ficou ligado so o conjunto seguro do teste: %s. Use DESLIGAR BOOSTER (RESTAURAR TUDO) para voltar ao original; ative o modo manualmente se quiser manter.\n",g_bench_final[0]?g_bench_final:"nenhum");
 fprintf(f,"RESUMO: um teste FPS focado para cada modo (leve, medio, pesado, diablo), sem duplicar. Ganho pode ser 0%% se ja estava no teto; em jogo/emulador o teste pratico confirma.\n");
 fprintf(f,"----------------------------------------\n");
 fflush(f);fsync(fileno(f));fclose(f);
 char msg[300];snprintf(msg,sizeof msg,"teste FPS %s: antes %.1f depois %.1f ganho %+.1f%%; conjunto seguro do teste ligado (RELATORIO.txt)",
   bench_mode_name(),g_bench_before_fps,g_bench_after_fps,gain);logmsg(msg);
}
static void bench_snapshot_str(char*out,size_t n){
 snap_t sn;snapshot(&sn);
 snprintf(out,n,"temp=%s cpu=%s %s gpu=%s %s servicos=%s",sn.thermal,sn.cpu,sn.cpufreq,sn.gpu,sn.gpufreq,sn.services);
}
static void run_bench_mode(int mode){
 g_bench_mode=mode;g_bench_bruto=(mode>=2);g_bench_thermal_abort=0;
 music_pause(1);
 int dur=4000;const char*e=getenv("BOOST_BENCH_MS");if(e&&atoi(e)>500)dur=atoi(e);
 int apply=!getenv("BOOST_BENCH_NOAPPLY");
 g_bench_applied[0]=0;g_bench_skipped[0]=0;g_bench_restored[0]=0;g_bench_final[0]=0;smart_reset();
 g_bench_before_mon[0]=0;g_bench_after_mon[0]=0;g_bench_final_mon[0]=0;
 video_set_vsync(0);
 {char m[400];snprintf(m,sizeof m,"[fps] TESTE FPS %s iniciado: ANTES tudo restaurado; DEPOIS modo correspondente; trava termica %d C; pesados restaurados ao terminar",bench_mode_name(),bench_thermal_limit());logmsg(m);}
 if(apply){logmsg("[fps] restaurando tudo antes de medir");do_restore();}
 else logmsg("[fps] BOOST_BENCH_NOAPPLY: sem aplicar/restaurar, so medicao");
 bench_snapshot_str(g_bench_before_mon,sizeof g_bench_before_mon);
 monitor_log("antes do teste FPS");
 logmsg("[fps] medindo ANTES (sem boost)");
 g_bench_before_fps=bench_phase(T("ANTES - SEM BOOST","BEFORE - NO BOOST","ANTES - SIN BOOST","ДО - БЕЗ BOOST"),dur,&g_bench_before_ms);
 {char m[300];snprintf(m,sizeof m,"[fps] FPS antes=%.1f; ativando modo %s",g_bench_before_fps,bench_mode_name());logmsg(m);}
 if(g_bench_thermal_abort){logmsg("[fps][termica] abortou ja no ANTES; nao aplica modo");}
 else bench_step(mode==0?"MODO LEVE":mode==1?"MODO MEDIO":mode==2?"MODO PESADO":"MODO DIABLO",NULL,mode==0?preset0:mode==1?preset1:mode==2?preset2:preset3,apply);
 bench_snapshot_str(g_bench_after_mon,sizeof g_bench_after_mon);
 monitor_log("depois de ativar modo do teste FPS");
 {char m[300];snprintf(m,sizeof m,"[fps] medindo DEPOIS (modo %s)",bench_mode_name());logmsg(m);}
 {char lab[80];snprintf(lab,sizeof lab,"%s - %s %s",T("DEPOIS","AFTER","DESPUES","ПОСЛЕ"),T("MODO","MODE","MODO","РЕЖИМ"),bench_mode_name());g_bench_after_fps=g_bench_thermal_abort?0:bench_phase(lab,dur,&g_bench_after_ms);}
 monitor_log("depois do teste FPS, antes de restaurar pesados");
 if(apply)bench_restore_heavy_and_safe();
 else bench_append(g_bench_restored,sizeof g_bench_restored,"nada aplicado");
 bench_snapshot_str(g_bench_final_mon,sizeof g_bench_final_mon);
 monitor_log("final do teste FPS (pesados restaurados, conjunto seguro ligado)");
 video_set_vsync(1);
 write_bench_report();
 g_bench=1;
 snprintf(g_msg,sizeof g_msg,"%s",g_bench_thermal_abort?T("TRAVA TERMICA: TESTE PARADO","THERMAL LIMIT: TEST STOPPED","LIMITE TERMICO: PRUEBA PARADA","ТЕПЛОВОЙ ЛИМИТ: ТЕСТ ОСТАНОВЛЕН"):T("TESTE FPS PRONTO","FPS TEST DONE","PRUEBA FPS LISTA","ТЕСТ FPS ГОТОВ"));
 if(music_on_pref())music_pause(0);
}

static int mode_level_on(void){
 int base=group_on("cpu")||group_on("gpu")||group_on("mem")||group_on("io")||group_on("ramauto");
 int medio=group_on("perfil")||group_on("irq")||group_on("jogoextra");
 int pesado=group_on("cpumax")||group_on("gpumax")||group_on("gpulock");
 int diablo=pesado&&(group_on("rede")||group_on("extras")||group_on("audiobuf")||group_on("zramextra")||group_on("brilho"));
 if(diablo)return 3;
 if(pesado)return 2;
 if(medio&&base)return 1;
 if(base)return 0;
 return -1;
}
static int item_is_on(int idx){
 const item_t*it=&g_items[idx];
 if(idx==IT_MODOLEVE)return mode_level_on()==0;
 if(idx==IT_MODOMEDIO)return mode_level_on()==1;
 if(idx==IT_MODOPESADO)return mode_level_on()==2;
 if(idx==IT_MODODIABLO)return mode_level_on()==3;
 if(idx==IT_RESTAURAR)return state_any()?1:0;
 if(idx==IT_MUSICA)return music_on_pref();
 if(idx==IT_ANIMACAO)return anim_on_pref();
 if(!it->group)return -1;
 return group_on(it->group);
}
static int item_blocked(int idx){return idx==IT_OC||idx==IT_VOLT||idx==IT_DTB;}
static void wrap_line(char lines[][160],int*nl,int maxl,const char*prefix,const char*text){
 char buf[1200];snprintf(buf,sizeof buf,"%s%s",prefix,text);
 int width=38;
 const char*p=buf;
 int first=1;
 while(*p&&*nl<maxl){
  int chars=utf8_count(p);
  if(chars<=width){snprintf(lines[(*nl)++],160,"%s%s",first?"":"  ",p);break;}
  const char*q=p,*cutp=NULL;
  for(int i=0;i<width&&*q;i++){if(*q==' ')cutp=q;utf8_next(&q);}
  if(!cutp||cutp-p<20)cutp=q;
  snprintf(lines[(*nl)++],160,"%s%.*s",first?"":"  ",(int)(cutp-p),p);
  p=cutp;while(*p==' ')p++;
  first=0;
 }
}
static int explain_lines(char lines[][160],int maxl){
 int nl=0,on=item_is_on(g_sel);
 const char*does=item_field(g_sel,1),*better=item_field(g_sel,2),
   *notbetter=item_field(g_sel,3),*gain=item_field(g_sel,4),*risk=item_field(g_sel,5);
 if(g_sel==IT_RESTAURAR){
  wrap_line(lines,&nl,maxl,T("DESLIGAR TUDO? ","TURN OFF ALL? ","APAGAR TODO? ","ВЫКЛЮЧИТЬ ВСЁ? "),
   T("Volta todos os ajustes ao original.","Restores every setting to the original.","Vuelve todos los ajustes al original.","Возвращает все настройки к оригиналу."));
  wrap_line(lines,&nl,maxl,"",T("Musica e volume ficam como estao.","Music and volume stay as they are.","Musica y volumen quedan como estan.","Музыка и громкость останутся как есть."));
  wrap_line(lines,&nl,maxl,"",T("A confirma. B cancela.","A confirms. B cancels.","A confirma. B cancela.","A подтверждает. B отменяет."));
  return nl;
 }
 if(g_confirm_short){
  wrap_line(lines,&nl,maxl,"",T("Voltar o backup do app?","Restore the app backup?","Volver el backup del app?","Восстановить резерв приложения?"));
  wrap_line(lines,&nl,maxl,"",T("A confirma. B cancela.","A confirms. B cancels.","A confirma. B cancela.","A подтверждает. B отменяет."));
  return nl;
 }
 if(g_page==AREA_SEGURA){
  if(on==1&&g_items[g_sel].group)
   wrap_line(lines,&nl,maxl,T("DESLIGAR? ","TURN OFF? ","APAGAR? ","ВЫКЛЮЧИТЬ? "),
    T("A volta este item ao original. B cancela.","A restores this item. B cancels.","A vuelve este item al original. B cancela.","A возвращает этот пункт. B отменяет."));
  else if(g_sel==IT_FPSLEVE)
   wrap_line(lines,&nl,maxl,T("TESTE: ","TEST: ","PRUEBA: ","ТЕСТ: "),
    T("Mede antes e depois do modo leve.","Measures before and after light mode.","Mide antes y despues del modo ligero.","Замер до и после лёгкого режима."));
  else
   wrap_line(lines,&nl,maxl,T("FAZ: ","DOES: ","HACE: ","ДЕЛАЕТ: "),does);
  wrap_line(lines,&nl,maxl,T("GANHO: ","GAIN: ","GANANCIA: ","ПРИРОСТ: "),gain);
  snap_t sn;snapshot(&sn);char dyn[256]="";
  if(g_sel==IT_CPU)snprintf(dyn,sizeof dyn,"%s CPU %s, governor %s.",T("Neste aparelho:","On this device:","En este aparato:","На этом устройстве:"),sn.cpufreq,sn.cpu);
  else if(g_sel==IT_GPU)snprintf(dyn,sizeof dyn,"%s GPU %s, governor %s.",T("Neste aparelho:","On this device:","En este aparato:","На этом устройстве:"),sn.gpufreq,sn.gpu);
  if(dyn[0])wrap_line(lines,&nl,maxl,"",dyn);
  return nl;
 }
 if(item_blocked(g_sel))
  wrap_line(lines,&nl,maxl,T("BLOQUEADO. ","BLOCKED. ","BLOQUEADO. ","ЗАБЛОКИРОВАНО. "),
   T("A ou B volta. Nada e escrito.","A or B goes back. Nothing is written.","A o B vuelve. Nada se escribe.","A или B назад. Ничего не записывается."));
 else if(on==1&&g_items[g_sel].group)
  wrap_line(lines,&nl,maxl,T("DESLIGAR? ","TURN OFF? ","APAGAR? ","ВЫКЛЮЧИТЬ? "),
   T("A volta este item ao original. B cancela.","A restores this item. B cancels.","A vuelve este item al original. B cancela.","A возвращает этот пункт. B отменяет."));
 else if(on==1&&g_sel==IT_MUSICA)
  wrap_line(lines,&nl,maxl,T("DESLIGAR? ","TURN OFF? ","APAGAR? ","ВЫКЛЮЧИТЬ? "),
   T("A desliga a musica. B cancela.","A turns music off. B cancels.","A apaga la musica. B cancela.","A выключает музыку. B отменяет."));
 else
  wrap_line(lines,&nl,maxl,T("ANTES DE LIGAR: ","BEFORE TURNING ON: ","ANTES DE ENCENDER: ","ПЕРЕД ВКЛЮЧЕНИЕМ: "),
   T("Confira o que muda.","Check what changes.","Revisa lo que cambia.","Проверь, что изменится."));
 if(nl<maxl)lines[nl++][0]=0;
 wrap_line(lines,&nl,maxl,T("FAZ: ","DOES: ","HACE: ","ДЕЛАЕТ: "),does);
 wrap_line(lines,&nl,maxl,T("AJUDA: ","HELPS: ","AYUDA: ","ПОМОГАЕТ: "),better);
 wrap_line(lines,&nl,maxl,T("NAO AJUDA: ","DOES NOT HELP: ","NO AYUDA: ","НЕ ПОМОГАЕТ: "),notbetter);
 wrap_line(lines,&nl,maxl,T("GANHO: ","GAIN: ","GANANCIA: ","ПРИРОСТ: "),gain);
 if(g_page==AREA_MEDIA||g_page==AREA_PERIGOSA||g_page==AREA_DIABLO)
  wrap_line(lines,&nl,maxl,T("RISCO: ","RISK: ","RIESGO: ","РИСК: "),risk);
 snap_t sn;snapshot(&sn);
 char dyn[512]="";
 const char*here=T("Neste aparelho:","On this device:","En este aparato:","На этом устройстве:");
 if(g_sel==IT_CPUMAX&&sn.cpu_max_khz>0&&sn.cpu_avail_max_khz>sn.cpu_max_khz)
  snprintf(dyn,sizeof dyn,"%s %s %lld MHz, %s %lld MHz = +%lld%%.",
   here,T("teto","limit","limite","лимит"),(sn.cpu_max_khz+500)/1000,
   T("tabela ate","table up to","tabla hasta","таблица до"),(sn.cpu_avail_max_khz+500)/1000,
   (long long)((sn.cpu_avail_max_khz-sn.cpu_max_khz)*100/sn.cpu_max_khz));
 else if(g_sel==IT_CPUMAX)
  snprintf(dyn,sizeof dyn,"%s %s %lld MHz, %s %lld MHz. %s = 0%%.",
   here,T("teto","limit","limite","лимит"),(sn.cpu_max_khz+500)/1000,
   T("tabela ate","table up to","tabla hasta","таблица до"),(sn.cpu_avail_max_khz+500)/1000,
   T("Sem passo acima","No step above","Sin paso arriba","Нет ступени выше"));
 else if(g_sel==IT_GPUMAX&&sn.gpu_max_hz>0&&sn.gpu_avail_max_hz>sn.gpu_max_hz)
  snprintf(dyn,sizeof dyn,"%s GPU %s %lld MHz, %s %lld MHz = +%lld%%.",
   here,T("teto","limit","limite","лимит"),(long long)((sn.gpu_max_hz+500000)/1000000),
   T("tabela ate","table up to","tabla hasta","таблица до"),(long long)((sn.gpu_avail_max_hz+500000)/1000000),
   (long long)((sn.gpu_avail_max_hz-sn.gpu_max_hz)*100/sn.gpu_max_hz));
 else if(g_sel==IT_GPUMAX)
  snprintf(dyn,sizeof dyn,"%s GPU %s. %s = 0%%.",here,sn.gpufreq,
   T("Sem passo acima do teto","No step above the limit","Sin paso sobre el limite","Нет ступени выше лимита"));
 else if(g_sel==IT_CPU)
  snprintf(dyn,sizeof dyn,"%s CPU %s, governor %s.",here,sn.cpufreq,sn.cpu);
 else if(g_sel==IT_GPU||g_sel==IT_GPULOCK)
  snprintf(dyn,sizeof dyn,"%s GPU %s, governor %s.",here,sn.gpufreq,sn.gpu);
 else if(g_sel==IT_VOLUME||g_sel==IT_MUSICA)
  snprintf(dyn,sizeof dyn,"%s: %d%% (%s 50%%).",T("Volume atual","Current volume","Volumen actual","Текущая громкость"),music_volume(),
   T("padrao","default","defecto","по умолчанию"));
 else if(g_sel==IT_TEMP||g_sel==IT_MONITOR||g_sel==IT_STATUS)
  snprintf(dyn,sizeof dyn,"%s %s %s, %s %ld MB.",here,T("temperatura","temperature","temperatura","температура"),sn.thermal,
   T("memoria livre","free memory","memoria libre","свободная память"),sn.mem_mb);
 if(dyn[0]){if(nl<maxl)lines[nl++][0]=0;wrap_line(lines,&nl,maxl,"",dyn);}
 return nl;
}
static int item_direct(int idx){

 return area_of(idx)==AREA_CONFIG&&idx!=IT_BACKUPR&&idx!=IT_RESTAURAR;
}
static void open_explain(void){
 g_explain=1;g_explain_scroll=0;g_confirm_short=(g_sel==IT_BACKUPR);
 char m[400];
 snprintf(m,sizeof m,"[explicacao] abrindo explicacao de %s (on=%d bloqueado=%d); A confirma, B cancela",
  g_items[g_sel].name,item_is_on(g_sel),item_blocked(g_sel));
 logmsg(m);
}

static int do_extras(void){
 int found=0,ok=0;
 static const char*pats[]={"/sys/class/leds/*/brightness","/sys/class/leds/*vibrator*/activate","/sys/class/thermal/thermal_zone*/policy",NULL};
 for(int i=0;pats[i];i++){char full[1400];snprintf(full,sizeof full,"%s%s",g_root,pats[i]);glob_t g;
  if(glob(full,0,NULL,&g))continue;
  for(size_t j=0;j<g.gl_pathc;j++){found++;const char*val=strstr(g.gl_pathv[j],"policy")?"step_wise":"0";
   int r=apply_prefixed("extras",g.gl_pathv[j],val);ok+=r;if(r)g_action_changed=1;
   char m[800];snprintf(m,sizeof m,"%s [extras] %s = %s",r?"OK":"FALHA",g.gl_pathv[j],val);logmsg(m);}
  globfree(&g);}
 if(!found){logmsg("[extras] nenhum LED/vibracao/politica termica conhecido; indisponivel, nada alterado");
  snprintf(g_action_detail,sizeof g_action_detail,"Extras leves indisponiveis neste aparelho: sem arquivo conhecido. Nada alterado, 0-1%%.");return 0;}
 snprintf(g_action_detail,sizeof g_action_detail,"Extras leves globais: %d ajuste(s) aplicado(s), 0-1%%. Restaurar volta.",ok);return ok;
}
static int do_audiobuf(void){
 static const char*rels[]={"/proc/asound/card0/pcm0p/sub0/prealloc","/sys/module/snd_pcm/parameters/preallocate_dma","/sys/module/snd_hda_intel/parameters/power_save",NULL};
 static const char*vals[]={"64","64","0"};
 int found=0,ok=0;
 for(int i=0;rels[i];i++){char path[1400];snprintf(path,sizeof path,"%s%s",g_root,rels[i]);struct stat st;if(stat(path,&st))continue;
  found++;int r=apply_prefixed("audiobuf",path,vals[i]);ok+=r;if(r)g_action_changed=1;
  char m[800];snprintf(m,sizeof m,"%s [audiobuf] %s = %s",r?"OK":"FALHA",path,vals[i]);logmsg(m);}
 if(!found){logmsg("[audiobuf] nenhum buffer de audio conhecido exposto; indisponivel, nada alterado");
  snprintf(g_action_detail,sizeof g_action_detail,"Audio buffer indisponivel neste OS: sem arquivo conhecido restauravel. Nada alterado, 0%% FPS.");return 0;}
 snprintf(g_action_detail,sizeof g_action_detail,"Audio buffer menor: %d ajuste(s), 0%% FPS/resposta. Pode chiar; restaurar volta.",ok);return ok;
}
static int do_fstrim(void){
 if(g_root[0]){logmsg("[fstrim] indisponivel neste sistema");snprintf(g_action_detail,sizeof g_action_detail,"FSTRIM indisponivel neste sistema. Nada mudou.");return 0;}
 if(access("/usr/sbin/fstrim",X_OK)&&access("/sbin/fstrim",X_OK)&&access("/usr/bin/fstrim",X_OK)){
  logmsg("[fstrim] comando fstrim nao encontrado; indisponivel");snprintf(g_action_detail,sizeof g_action_detail,"FSTRIM indisponivel neste OS: comando nao encontrado. Nada alterado.");return 0;}
 int rc=system("fstrim -v /userdata 2>/dev/null || fstrim -v /roms 2>/dev/null || fstrim -v / 2>/dev/null");
 char m[300];snprintf(m,sizeof m,"[fstrim] fstrim manual retornou %d",rc);logmsg(m);
 snprintf(g_action_detail,sizeof g_action_detail,"FSTRIM manual %s. 0-3%% carregamento/escrita; nenhum save/rom/config apagado.",rc==0?"concluido":"nao aplicado neste OS");
 if(rc==0)g_action_changed=1;
 return rc==0;
}
static int do_teste_sd(void){
 long avail=memavail_kb()/1024;char m[600];
 double mbs=sd_read_benchmark();
 snprintf(m,sizeof m,"[teste-sd] RAM livre=%ldMB zram=%s swap=%ldMB leitura_sd=%.1fMB/s readahead_sugerido=%dKB; somente leitura",avail,has_zram()?"sim":"nao",meminfo_kb("SwapTotal:")/1024,mbs,smart_readahead_kb());logmsg(m);
 snprintf(g_action_detail,sizeof g_action_detail,"Teste SD/RAM somente leitura: RAM livre %ld MB, zram %s, leitura SD %.1f MB/s (pode vir do cache). Gargalo provavel: %s. 0%% direto.",avail,has_zram()?"presente":"ausente",mbs,avail<120?"RAM apertada":(mbs>0&&mbs<15?"cartao SD lento":(has_zram()?"CPU/GPU ou cartao":"RAM/swap ou cartao")));
 return 1;
}

typedef struct{int id;const char*cat;const char*name;int level;const char*gain;const char*pat;const char*val;} novo_t;
static const novo_t g_novos[]={
{1,"CPU","Limite de subida do schedutil",1,"0-5% FPS; pode ser 0%","/sys/devices/system/cpu/cpufreq/policy*/schedutil/rate_limit_up_us","500"},
{2,"CPU","Limite de descida do schedutil",1,"0-5% FPS; pode ser 0%","/sys/devices/system/cpu/cpufreq/policy*/schedutil/rate_limit_down_us","20000"},
{3,"CPU","Boost de iowait do schedutil",1,"0-5% FPS; pode ser 0%","/sys/devices/system/cpu/cpufreq/policy*/schedutil/iowait_boost_enable","1"},
{4,"CPU","Governor por cluster",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{5,"CPU","Piso dinâmico por carga",2,"0-8% FPS; pode ser 0%",NULL,NULL},
{6,"CPU","Teto térmico gradual de CPU",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{7,"CPU","Uclamp mínimo do jogo",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{8,"CPU","Uclamp máximo de fundo",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{9,"CPU","Cpuset de primeiro plano",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{10,"CPU","Cpuset de fundo",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{11,"CPU","Sched boost na abertura",1,"0-5% FPS; pode ser 0%","/proc/sys/kernel/sched_boost","1"},
{12,"CPU","Mínimo de núcleos online",2,"0-8% FPS; pode ser 0%","/sys/devices/system/cpu/cpu[1-9]/online","1"},
{13,"CPU","Desligar núcleo ocioso econômico",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{14,"CPU","Escolha do governor cpuidle",1,"0-5% FPS; pode ser 0%","/sys/devices/system/cpu/cpuidle/current_governor","menu"},
{15,"CPU","Latência máxima cpuidle do jogo",2,"0-8% FPS; pode ser 0%",NULL,NULL},
{16,"CPU","Timer slack de fundo",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{17,"CPU","Afinidade de workqueues",1,"0-5% FPS; pode ser 0%","/sys/devices/virtual/workqueue/cpumask","c"},
{18,"CPU","Nice de kworkers",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{19,"CPU","Prioridade de threads IRQ",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{20,"CPU","OPP de menor latência",2,"0-8% FPS; pode ser 0%",NULL,NULL},
{21,"CPU","Autogroup do escalonador",1,"0-5% FPS; pode ser 0%","/proc/sys/kernel/sched_autogroup_enabled","1"},
{22,"CPU","Latency nice",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{23,"CPU","SCHED_IDLE para fundo",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{24,"CPU","SCHED_BATCH para cache",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{25,"CPU","Prioridade realtime só do áudio",3,"0-10% FPS; pode ser 0%",NULL,NULL},
{26,"CPU","Watchdog de CPU temporário",3,"0-10% FPS; pode ser 0%",NULL,NULL},
{27,"GPU","Carga alvo do devfreq",1,"0-5% FPS; pode ser 0%","/sys/class/devfreq/*gpu*/simple_ondemand/target_load","80"},
{28,"GPU","Downdifferential do devfreq",1,"0-5% FPS; pode ser 0%","/sys/class/devfreq/*gpu*/simple_ondemand/downdifferential","10"},
{29,"GPU","Piso dinâmico por frame time",2,"0-8% FPS; pode ser 0%",NULL,NULL},
{30,"GPU","Teto térmico gradual de GPU",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{31,"GPU","Histerese DVFS da GPU",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{32,"GPU","Limite de threads do compilador shader",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{33,"GPU","Teto do cache de shader",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{34,"GPU","Compressão do cache de shader",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{35,"GPU","Threaded optimization OpenGL",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{36,"GPU","Glthread da Mesa",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{37,"GPU","Tamanho máximo do disk cache Mesa",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{38,"GPU","Cache Mesa somente leitura",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{39,"GPU","Pipeline cache Vulkan persistente",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{40,"GPU","Present mode mailbox",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{41,"GPU","Swap interval adaptativo",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{42,"GPU","Triple buffering opcional",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{43,"GPU","Limite de quadros à frente",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{44,"GPU","Prioridade de contexto GPU",2,"0-8% FPS; pode ser 0%",NULL,NULL},
{45,"GPU","Registro de reset de GPU",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{46,"GPU","Estado de resfriamento devfreq",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{47,"GPU","Governor do barramento GPU",1,"0-5% FPS; pode ser 0%","/sys/class/devfreq/*bus*/governor","performance"},
{48,"GPU","QoS de memória para GPU",2,"0-8% FPS; pode ser 0%",NULL,NULL},
{49,"GPU","Reserva de banda do display",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{50,"GPU","Clock gating da GPU",3,"0-10% FPS; pode ser 0%",NULL,NULL},
{51,"GPU","Atraso de power gating GPU",3,"0-10% FPS; pode ser 0%",NULL,NULL},
{52,"GPU","Teto global de anisotropia",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{53,"GPU","Viés LOD de textura global",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{54,"GPU","Pacing por timestamp GPU",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{55,"GPU","Amostragem menor de uso GPU",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{56,"Memória","MGLRU liga/desliga",1,"0-5% FPS; pode ser 0%","/sys/kernel/mm/lru_gen/enabled","y"},
{57,"Memória","TTL mínimo do MGLRU",2,"0-8% FPS; pode ser 0%","/sys/kernel/mm/lru_gen/min_ttl_ms","1000"},
{58,"Memória","NUMA balancing desligado",0,"0-2% FPS; pode ser 0%","/proc/sys/kernel/numa_balancing","0"},
{59,"Memória","Modo defrag THP",1,"0-5% FPS; pode ser 0%","/sys/kernel/mm/transparent_hugepage/defrag","defer+madvise"},
{60,"Memória","Sono do khugepaged",1,"0-5% FPS; pode ser 0%","/sys/kernel/mm/transparent_hugepage/khugepaged/scan_sleep_millisecs","10000"},
{61,"Memória","Razão overcommit",1,"0-5% FPS; pode ser 0%","/proc/sys/vm/overcommit_ratio","100"},
{62,"Memória","Heurística overcommit",1,"0-5% FPS; pode ser 0%","/proc/sys/vm/overcommit_memory","0"},
{63,"Memória","Ajuste lowmemkiller de fundo",2,"0-8% FPS; pode ser 0%",NULL,NULL},
{64,"Memória","Limite thrashing do lmkd",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{65,"Memória","Gatilho PSI de memória",1,"0-5% FPS; pode ser 0%","/proc/pressure/memory",NULL},
{66,"Memória","Cgroup memory.high de fundo",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{67,"Memória","Cgroup memory.max de cache",2,"0-8% FPS; pode ser 0%",NULL,NULL},
{68,"Memória","Prioridade swap zram contra SD",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{69,"Memória","Writeback zram para SD",3,"0-10% FPS; pode ser 0%",NULL,NULL},
{70,"Memória","Streams de compressão zram",1,"0-5% FPS; pode ser 0%","/sys/block/zram*/max_comp_streams","2"},
{71,"Memória","Relatório de reserva CMA",0,"0-2% FPS; pode ser 0%","/proc/meminfo",NULL},
{72,"Memória","Reclaim de cache inode",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{73,"Memória","Proteção workingset de page cache",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{74,"Memória","Arenas malloc do jogo",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{75,"Memória","Limiar malloc_trim glibc",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{76,"Memória","Thread de fundo jemalloc",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{77,"Memória","Atraso de purga mimalloc",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{78,"Memória","QoS de banda para CPU",2,"0-8% FPS; pode ser 0%",NULL,NULL},
{79,"Memória","Pressão de reclaim por cgroup",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{80,"Memória","Reserva de páginas para áudio",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{81,"SD/IO","Readahead adaptativo",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{82,"SD/IO","Readahead só da pasta ROM",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{83,"SD/IO","Profundidade da fila bloco",1,"0-5% FPS; pode ser 0%","/sys/block/mmcblk*/queue/nr_requests","64"},
{84,"SD/IO","Peso BFQ do primeiro plano",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{85,"SD/IO","BFQ low latency",1,"0-5% FPS; pode ser 0%","/sys/block/mmcblk*/queue/iosched/low_latency","1"},
{86,"SD/IO","Expire de leitura mq-deadline",1,"0-5% FPS; pode ser 0%","/sys/block/mmcblk*/queue/iosched/read_expire","250"},
{87,"SD/IO","Expire de escrita mq-deadline",1,"0-5% FPS; pode ser 0%","/sys/block/mmcblk*/queue/iosched/write_expire","5000"},
{88,"SD/IO","Fifo batch mq-deadline",1,"0-5% FPS; pode ser 0%","/sys/block/mmcblk*/queue/iosched/fifo_batch","16"},
{89,"SD/IO","Nomerges da fila",1,"0-5% FPS; pode ser 0%","/sys/block/mmcblk*/queue/nomerges","1"},
{90,"SD/IO","Relatório rotational do cartão",0,"0-2% FPS; pode ser 0%","/sys/block/mmcblk*/queue/rotational",NULL},
{91,"SD/IO","Discard max bytes",1,"0-5% FPS; pode ser 0%","/sys/block/mmcblk*/queue/discard_max_bytes","8388608"},
{92,"SD/IO","Relatório granularidade discard",0,"0-2% FPS; pode ser 0%","/sys/block/mmcblk*/queue/discard_granularity",NULL},
{93,"SD/IO","Intervalo journal filesystem",3,"0-10% FPS; pode ser 0%",NULL,NULL},
{94,"SD/IO","Modo data ext4",3,"0-10% FPS; pode ser 0%",NULL,NULL},
{95,"SD/IO","GC urgente F2FS",2,"0-8% FPS; pode ser 0%","/sys/fs/f2fs/*/gc_urgent","1"},
{96,"SD/IO","Política discard F2FS",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{97,"SD/IO","Política sync exFAT",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{98,"SD/IO","Mount noatime",2,"0-8% FPS; pode ser 0%",NULL,NULL},
{99,"SD/IO","Relatime contra strictatime",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{100,"SD/IO","Expire dirty pages",1,"0-5% FPS; pode ser 0%","/proc/sys/vm/dirty_expire_centisecs","3000"},
{101,"SD/IO","Teto dirty do primeiro plano",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{102,"SD/IO","Agrupar fsync de save",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{103,"SD/IO","O_DIRECT para asset grande",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{104,"SD/IO","Janela readahead mmap",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{105,"SD/IO","Fadvise willneed da ROM",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{106,"SD/IO","Fadvise dontneed de cache",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{107,"SD/IO","Profundidade io_uring",1,"0-5% FPS; pode ser 0%",NULL,NULL},
{108,"SD/IO","Teto de threads AIO",1,"0-5% FPS; pode ser 0%","/proc/sys/fs/aio-max-nr","1048576"},
{109,"SD/IO","Relatório modo MMC",0,"0-2% FPS; pode ser 0%","/sys/class/mmc_host/mmc*/mmc*:*/cid",NULL},
{110,"SD/IO","Teto térmico relógio MMC",0,"0-2% FPS; pode ser 0%",NULL,NULL},
{111,"SD/IO","Saúde estimada do SD",0,"0-2% FPS; pode ser 0%","/sys/class/mmc_host/mmc*/mmc*:*/life_time",NULL},
};
#define NNOVOS ((int)(sizeof(g_novos)/sizeof(g_novos[0])))
static int novo_apply_one(const novo_t*it){
 char m[1200];
 if(!it->pat){snprintf(m,sizeof m,"[novo %d] %s/%s INDISPONIVEL: sem no sysfs/proc seguro conhecido neste build de teste; nao fingido [ON] (ganho estimado %s)",it->id,it->cat,it->name,it->gain);logmsg(m);return 0;}
 char full[1400];snprintf(full,sizeof full,"%s%s",g_root,it->pat);
 glob_t gl;memset(&gl,0,sizeof gl);
 if(glob(full,0,NULL,&gl)||!gl.gl_pathc){snprintf(m,sizeof m,"[novo %d] %s/%s INDISPONIVEL: no nao existe (%s)",it->id,it->cat,it->name,it->pat);logmsg(m);globfree(&gl);return 0;}
 int applied=0,already=0,failed=0,reported=0;
 for(size_t i=0;i<gl.gl_pathc;i++){
  char old[512]="";if(!readf(gl.gl_pathv[i],old,sizeof old)){failed++;continue;}
  if(!it->val){reported++;snprintf(m,sizeof m,"[novo %d] %s/%s SOMENTE LEITURA %s=%.180s (sem ajuste, nao conta como aplicado)",it->id,it->cat,it->name,gl.gl_pathv[i],old);logmsg(m);continue;}
  char key[1500];snprintf(key,sizeof key,"novo:%d:%s",it->id,gl.gl_pathv[i]);
  if(!strcmp(old,it->val)){already++;snprintf(m,sizeof m,"[novo %d] %s/%s JA ESTAVA %s=%s",it->id,it->cat,it->name,gl.gl_pathv[i],old);logmsg(m);continue;}
  state_save(key,old);g_last_err[0]=0;
  int wrote=writef(gl.gl_pathv[i],it->val);
  char now[512]="?";readf(gl.gl_pathv[i],now,sizeof now);
  int ok=wrote&&!strcmp(now,it->val);
  if(ok){applied++;snprintf(m,sizeof m,"[novo %d] %s/%s APLICADO %s: %s -> %s",it->id,it->cat,it->name,gl.gl_pathv[i],old,now);}
  else{failed++;snprintf(m,sizeof m,"[novo %d] %s/%s FALHA %s: %s -> %s (ficou %s; %s)",it->id,it->cat,it->name,gl.gl_pathv[i],old,it->val,now,g_last_err[0]?g_last_err:"valor nao mudou");if(!strcmp(now,old))state_remove(key);}
  logmsg(m);
 }
 globfree(&gl);
 if(applied)return 2;
 if(already&&!failed)return 1;
 (void)reported;
 return 0;
}
static int novos_apply_level(int level){
 int applied=0,already=0,unavail=0,total=0;char m[900];
 const char*label=level==0?"LEVE":level==1?"MEDIO":level==2?"PESADO":"DIABLO";
 snprintf(m,sizeof m,"[novos] itens novos CPU/GPU/memoria/SD do nivel %s: sequencial um por vez, com pausa e conferencia termica",label);logmsg(m);
 for(int i=0;i<NNOVOS;i++){
  if(g_novos[i].level!=level)continue;
  total++;
  long long tc=bench_temp_c();int lim=bench_thermal_limit();
  if(tc>=lim){snprintf(m,sizeof m,"[novos] PAROU antes do item %d: temperatura %lld C >= trava %d C",g_novos[i].id,tc,lim);logmsg(m);break;}
  {struct timespec ts={0,5000000L};nanosleep(&ts,NULL);}
  int r=novo_apply_one(&g_novos[i]);
  if(r==2)applied++;else if(r==1)already++;else unavail++;
 }
 snprintf(m,sizeof m,"[novos] nivel %s fim: total=%d aplicados=%d ja_estavam=%d indisponiveis_ou_falha=%d",label,total,applied,already,unavail);logmsg(m);
 if(applied)g_action_changed=1;
 return applied+already;
}
typedef int(*preset_fn_t)(void);
typedef struct{const char*name;const char*group;preset_fn_t fn;int critical;} preset_step_t;
static int g_preset_stopped=0,g_preset_applied=0,g_preset_already=0,g_preset_unavail=0;
static void preset_pause(void){
 const char*e=getenv("BOOST_PRESET_PAUSE_MS");int ms=e?atoi(e):250;
 if(ms<0)ms=0;
 if(ms>2000)ms=2000;
 if(ms){struct timespec ts={ms/1000,(long)(ms%1000)*1000000L};nanosleep(&ts,NULL);}
}
static int preset_apply(const char*label,const preset_step_t*steps,int n,int sequential){
 int applied=0,already=0,unavail=0;
 char m[700];snprintf(m,sizeof m,"[modo] %s iniciado: combinacao curada sem conflito%s, nao e ativar tudo",label,sequential?", sequencial um item por vez com pausa e conferencia":"");logmsg(m);
 for(int i=0;i<n;i++){
  if(g_preset_stopped)break;
  if(sequential){
   long long tc=bench_temp_c();int lim=bench_thermal_limit();
   if(tc>=lim){
    g_preset_stopped=1;
    snprintf(m,sizeof m,"[modo] %s PAROU antes de %s: temperatura %lld C >= trava %d C. Itens ja aplicados ficam; nao continuou ativando.",label,steps[i].name,tc,lim);logmsg(m);
    snprintf(g_action_detail,sizeof g_action_detail,"%s PAROU por temperatura %lld C (trava %d C) antes de %s. Ficou so o que ja aplicou; saia, esfrie e teste.",label,tc,lim,steps[i].name);
    break;
   }
   if(i>0)preset_pause();
  }
  if(steps[i].group&&group_on(steps[i].group)){already++;snprintf(m,sizeof m,"[modo] %s: %s ja estava [ON]",label,steps[i].name);logmsg(m);continue;}
  int r=steps[i].fn();
  if(r>0){applied++;snprintf(m,sizeof m,"[modo] %s: %s aplicado (retorno=%d)",label,steps[i].name,r);logmsg(m);}
  else{
   unavail++;snprintf(m,sizeof m,"[modo] %s: %s indisponivel/falha (retorno=%d)%s",label,steps[i].name,r,steps[i].critical?" CRITICO":"");logmsg(m);
   if(sequential&&steps[i].critical){
    g_preset_stopped=1;
    snprintf(m,sizeof m,"[modo] %s PAROU: item critico %s falhou. Nao continuou ativando; ficou so o que ja aplicou, sem tela preta/cinza por ativar tudo de uma vez.",label,steps[i].name);logmsg(m);
    snprintf(g_action_detail,sizeof g_action_detail,"%s PAROU em %s (critico falhou). Ficou so o que ja aplicou; veja RELATORIO.txt, saia e teste.",label,steps[i].name);
    break;
   }
  }
 }
 g_preset_applied+=applied;g_preset_already+=already;g_preset_unavail+=unavail;
 if(!g_preset_stopped)
  snprintf(g_action_detail,sizeof g_action_detail,"%s: %d aplicado(s), %d ja ligado(s), %d indisponivel(is), %d ja otimizado(s) sem reaplicar. Nada restaurado ao sair; saia e teste no jogo.",label,g_preset_applied,g_preset_already,g_preset_unavail,g_smart_already);
 snprintf(m,sizeof m,"[modo] %s fim: aplicados=%d ja=%d indisponiveis=%d parado=%d",label,applied,already,unavail,g_preset_stopped);logmsg(m);
 if(applied)g_action_changed=1;
 return applied+already;
}
static int do_preset(int level){
 static const preset_step_t leve[]={{"CPU PERFORMANCE","cpu",do_cpu,1},{"GPU PERFORMANCE","gpu",do_gpu,1},{"MEMORIA/ZRAM + CACHE","mem",do_mem,0},{"RAM AUTOMATICA","ramauto",do_ram_auto,0},{"SD/IO + WRITEBACK","io",do_io,0},{"RESPOSTA TELA/SOM/CTRL","resposta",do_resposta,0},{"MODO JOGO","jogo",do_jogo,0},{"TESTE SD/RAM GLOBAL (detector)",NULL,do_teste_sd,0},{"MONITOR TEMPERATURA (aviso)",NULL,do_temp_monitor,0}};
 static const preset_step_t medio_extra[]={{"PERFIL GLOBAL","perfil",do_perfil,0},{"IRQ NOS NUCLEOS CERTOS","irq",do_irq,0},{"MODO JOGO EXTRA","jogoextra",do_jogo_extra,0}};
 static const preset_step_t pesado_extra[]={{"DESBLOQUEAR CPU MAX","cpumax",do_cpumax,1},{"DESBLOQUEAR GPU MAX","gpumax",do_gpumax,1},{"GPU TRAVADA NO MAX","gpulock",do_gpulock,1},{"CPU SEM DORMIR","cpunodorme",do_cpu_nodorme,1}};
 static const preset_step_t diablo_extra[]={{"AUDIO BUFFER MENOR","audiobuf",do_audiobuf,0},{"MODO AVIAO (REDE/BT)","rede",do_rede,0},{"BRILHO ECONOMIA","brilho",do_brilho,0},{"EXTRAS LEVES GLOBAIS","extras",do_extras,0},{"ZRAM EXTRA + IDLE","zramextra",do_zram_extra,0},{"CACHE SHADER/TEMP",NULL,do_limpar_cache,0},{"FSTRIM MANUAL SD",NULL,do_fstrim,0}};
 const char*label=level==0?"MODO LEVE":level==1?"MODO MEDIO":level==2?"MODO PESADO":"MODO DIABLO";
 int seq=1;
 {long long tc=bench_temp_c();int lim=bench_thermal_limit();
  if(tc>=70){char m[400];snprintf(m,sizeof m,"[inteligencia][termica] %s comecando a %lld C (trava de teste %d C): sequencial um por vez; no uso normal nao baixo clock sem voce escolher, so aviso e paro a sequencia na trava",label,tc,lim);logmsg(m);}}
 g_preset_stopped=0;g_preset_applied=0;g_preset_already=0;g_preset_unavail=0;
 int ok=preset_apply(label,leve,(int)(sizeof leve/sizeof leve[0]),seq);
 if(!g_preset_stopped)ok+=novos_apply_level(0);
 if(level>=1&&!g_preset_stopped){ok+=preset_apply(label,medio_extra,(int)(sizeof medio_extra/sizeof medio_extra[0]),seq);if(!g_preset_stopped)ok+=novos_apply_level(1);}
 if(level>=2&&!g_preset_stopped){ok+=preset_apply(label,pesado_extra,(int)(sizeof pesado_extra/sizeof pesado_extra[0]),seq);if(!g_preset_stopped)ok+=novos_apply_level(2);}
 if(level>=3&&!g_preset_stopped){ok+=preset_apply(label,diablo_extra,(int)(sizeof diablo_extra/sizeof diablo_extra[0]),seq);if(!g_preset_stopped)ok+=novos_apply_level(3);}
 if(level>=2)g_danger_session=1;
 return ok;
}
static int count_groups_on(const char**groups){int n=0;for(int i=0;groups[i];i++)if(group_on(groups[i]))n++;return n;}
static int lock_check(int idx,char*why,size_t n){
 static const char*medium[]={"perfil","prio","cpunodorme","irq","audiobuf","jogoextra","rede","brilho","zramextra",NULL};
 static const char*danger[]={"cpumax","gpumax","gpulock",NULL};
 int area=area_of(idx);
 if(area==AREA_MEDIA&&count_groups_on(medium)>=4){snprintf(why,n,"Trava anti-tudo: ja ha 4 itens medios ligados. Saia, teste no jogo ou desligue um antes de outro.");return 0;}
 if((area==AREA_PERIGOSA||area==AREA_DIABLO||g_page==AREA_DIABLO)&&count_groups_on(danger)>=3){snprintf(why,n,"Trava anti-tudo: ja ha 3 itens perigosos ligados. Nao ativar tudo; restaure ou reinicie.");return 0;}
 if((area==AREA_PERIGOSA||area==AREA_DIABLO||g_page==AREA_DIABLO)&&g_danger_session){snprintf(why,n,"Trava anti-tudo: pesado ja ativado nesta abertura. Saia, teste no jogo e reabra antes de outro perigoso.");return 0;}
 if(idx==IT_PRIO&&group_on("perfil")){snprintf(why,n,"Trava de conflito: PERFIL GLOBAL ja cuida de prioridade/afinidade. Desligue ele antes.");return 0;}
 if(idx==IT_PERFIL&&group_on("prio")){snprintf(why,n,"Trava de conflito: PRIORIDADE/AFINIDADE ja ligada. Desligue ela antes do PERFIL GLOBAL.");return 0;}
 if(idx==IT_AUDIOBUF&&group_on("resposta")){snprintf(why,n,"Trava de conflito: RESPOSTA TELA/SOM/CTRL ja mexe no som. Desligue ela antes do AUDIO BUFFER.");return 0;}
 if(idx==IT_CPUNODORME&&group_on("extras")){snprintf(why,n,"Trava de conflito: EXTRAS LEVES com politica termica silenciosa briga com CPU SEM DORMIR.");return 0;}
 if(idx==IT_REDE&&group_on("jogoextra")){snprintf(why,n,"Trava de conflito: MODO JOGO EXTRA ja ligado; teste ele antes do MODO AVIAO.");return 0;}
 return 1;
}

static const char*result_tr(void){
 if(strstr(g_last_result,"NAO APLICOU"))return T("NAO APLICOU","NOT APPLIED","NO APLICADO","НЕ ПРИМЕНЕНО");
 if(strstr(g_last_result,"SEM ALTERACAO"))return T("SEM ALTERACAO","NO CHANGE","SIN CAMBIO","БЕЗ ИЗМЕНЕНИЙ");
 if(strstr(g_last_result,"RESTAUROU EM PARTE"))return T("RESTAUROU EM PARTE","PARTLY RESTORED","RESTAURADO EN PARTE","ЧАСТИЧНО ВОССТАНОВЛЕНО");
 if(strstr(g_last_result,"DESLIGOU O BOOSTER"))return T("BOOSTER DESLIGADO","BOOSTER OFF","BOOSTER APAGADO","BOOSTER ВЫКЛЮЧЕН");
 if(strstr(g_last_result,"EM PARTE")||strstr(g_last_result,"O QUE DAVA"))return T("APLICOU EM PARTE","PARTLY APPLIED","APLICADO EN PARTE","ЧАСТИЧНО ПРИМЕНЕНО");
 if(strstr(g_last_result,"APLICOU"))return T("APLICOU","APPLIED","APLICADO","ПРИМЕНЕНО");
 return g_last_result;
}
static void activate(void){
 int ok=0;const char*what="";snap_t before,after;
 g_action_detail[0]=0;g_action_changed=0;smart_reset();
 {char m[400];snprintf(m,sizeof m,"opcao ativada: indice=%d nome=%s direto=%d",g_sel,g_items[g_sel].name,item_direct(g_sel));logmsg(m);}
 snapshot(&before);
 if((g_sel==IT_MODOPESADO||g_sel==IT_MODODIABLO)&&g_danger_session){
   const char*why="Trava anti-tudo: pesado/diablo ja ativado nesta abertura. Saia, teste no jogo e reabra antes de outro pesado.";
   logmsg(why);snprintf(g_msg,sizeof g_msg,"%s",T("LIMITE ATINGIDO - VEJA O RELATORIO","LIMIT REACHED - SEE REPORT","LIMITE ALCANZADO - MIRA EL INFORME","ЛИМИТ ДОСТИГНУТ - СМОТРИ ОТЧЁТ"));
   snprintf(g_action_detail,sizeof g_action_detail,"%s",why);
   snapshot(&after);write_report("TRAVA ANTI-TUDO",&before,&after,0);return;
 }
 {const item_t*it=&g_items[g_sel];
  if(it->group&&!group_on(it->group)&&(area_of(g_sel)==AREA_MEDIA||area_of(g_sel)==AREA_PERIGOSA||area_of(g_sel)==AREA_DIABLO||g_page==AREA_DIABLO)){
   char why[300]="";
   if(!lock_check(g_sel,why,sizeof why)){
    logmsg(why);snprintf(g_msg,sizeof g_msg,"%s",T("LIMITE ATINGIDO - VEJA O RELATORIO","LIMIT REACHED - SEE REPORT","LIMITE ALCANZADO - MIRA EL INFORME","ЛИМИТ ДОСТИГНУТ - СМОТРИ ОТЧЁТ"));
    snprintf(g_action_detail,sizeof g_action_detail,"%s",why);
    snapshot(&after);write_report("TRAVA ANTI-TUDO",&before,&after,0);return;
   }
  }
 }
 switch(g_sel){
  case IT_CPU:if(group_on("cpu")){ok=restore_group("cpu");what="CPU PERFORMANCE DESLIGAR";}else{ok=do_cpu();what="CPU PERFORMANCE LIGAR";}break;
  case IT_CPUMAX:if(group_on("cpumax")){ok=restore_cpumax();what="DESBLOQUEAR CPU MAX DESLIGAR";}else{ok=do_cpumax();what="DESBLOQUEAR CPU MAX LIGAR";}break;
  case IT_GPU:if(group_on("gpu")){ok=restore_group("gpu");what="GPU PERFORMANCE DESLIGAR";}else{ok=do_gpu();what="GPU PERFORMANCE LIGAR";}break;
  case IT_GPUMAX:if(group_on("gpumax")){ok=restore_gpumax();what="DESBLOQUEAR GPU MAX DESLIGAR";}else{ok=do_gpumax();what="DESBLOQUEAR GPU MAX LIGAR";}break;
  case IT_GPULOCK:if(group_on("gpulock")){ok=restore_group("gpulock");what="GPU TRAVADA NO MAXIMO DESLIGAR";}else{ok=do_gpulock();what="GPU TRAVADA NO MAXIMO LIGAR";}break;
  case IT_MEM:if(group_on("mem")){ok=restore_group("mem");what="MEMORIA/ZRAM DESLIGAR";}else{ok=do_mem();what="MEMORIA/ZRAM + CACHE LIGAR";}break;
  case IT_IO:if(group_on("io")){ok=restore_group("io");what="DISCO/IO DESLIGAR";}else{ok=do_io();what="DISCO/IO + WRITEBACK LIGAR";}break;
  case IT_JOGO:if(group_on("jogo")){ok=restore_group("jogo");what="MODO JOGO DESLIGAR (RELIGAR SERVICOS)";}else{ok=do_jogo();what="MODO JOGO LIGAR (PARAR SERVICOS)";}break;
  case IT_JOGOEXTRA:if(group_on("jogoextra")){ok=restore_group("jogoextra");what="MODO JOGO EXTRA DESLIGAR";}else{ok=do_jogo_extra();what="MODO JOGO EXTRA LIGAR";}break;
  case IT_REDE:if(group_on("rede")){ok=restore_group("rede");what="REDE/BT MODO JOGO DESLIGAR";}else{ok=do_rede();what="REDE/BT MODO JOGO LIGAR";}break;
  case IT_BRILHO:if(group_on("brilho")){ok=restore_group("brilho");what="BRILHO ECONOMIA DESLIGAR";}else{ok=do_brilho();what="BRILHO ECONOMIA LIGAR";}break;
  case IT_LIMPAR:ok=do_limpar_cache();what="LIMPAR SHADERS/TEMP";break;
  case IT_ZRAMEXTRA:if(group_on("zramextra")){ok=restore_group("zramextra");what="ZRAM EXTRA DESLIGAR";}else{ok=do_zram_extra();what="ZRAM EXTRA LIGAR";}break;
  case IT_TEMP:ok=do_temp_monitor();what="MONITOR TEMPERATURA";break;
  case IT_PRIO:if(group_on("prio")){ok=restore_group("prio");what="PRIORIDADE/AFINIDADE DESLIGAR";}else{ok=do_prioridade();what="PRIORIDADE/AFINIDADE LIGAR";}break;
  case IT_MONITOR:ok=do_monitor_live();what="MONITOR AO VIVO";break;
  case IT_BACKUP:ok=do_backup_config(0);what="BACKUP CONFIG BOOST";break;
  case IT_BACKUPR:ok=do_backup_config(1);what="RESTAURAR BACKUP";break;
  case IT_MUSICA:ok=do_music_toggle();what=music_on_pref()?"MUSICA DO MENU LIGAR":"MUSICA DO MENU DESLIGAR";break;
  case IT_IDIOMA:g_lang_screen=1;g_lang_first=0;g_lang_sel=g_lang;logmsg("[idioma] tela de idioma aberta pela configuracao");return;
  case IT_INTERFACE:g_ui_screen=1;g_ui_first=0;g_ui_sel=g_ui_mode;logmsg("[interface] tela simples/avancada aberta pela configuracao");return;
  case IT_VOLUME:g_volume_screen=1;logmsg("[musica] tela de volume aberta");snprintf(g_msg,sizeof g_msg,"%s: %d%%",item_name(IT_VOLUME),music_volume());return;
  case IT_RESTAURAR:ok=do_restore();what="DESLIGAR BOOSTER (RESTAURAR TUDO)";break;
  case IT_STATUS:monitor_log("status");g_status=1;
   snprintf(g_msg,sizeof g_msg,"%s",item_name(IT_STATUS));return;
  case IT_FPSLEVE:run_bench_mode(0);return;
  case IT_FPSMEDIO:run_bench_mode(1);return;
  case IT_FPSPESADO:run_bench_mode(2);return;
  case IT_FPSDIABLO:run_bench_mode(3);return;
  case IT_SAIR:logmsg("SAIR direto pela configuracao do app");g_quit=1;return;
  case IT_RAMAUTO:if(group_on("ramauto")){ok=restore_group("ramauto");what="RAM AUTOMATICA DESLIGAR";}else{ok=do_ram_auto();what="RAM AUTOMATICA LIGAR";}break;
  case IT_RESPOSTA:if(group_on("resposta")){ok=restore_group("resposta");what="RESPOSTA TELA/SOM/CTRL DESLIGAR";}else{ok=do_resposta();what="RESPOSTA TELA/SOM/CTRL LIGAR";}break;
  case IT_CPUNODORME:if(group_on("cpunodorme")){ok=restore_group("cpunodorme");what="CPU SEM DORMIR DESLIGAR";}else{ok=do_cpu_nodorme();what="CPU SEM DORMIR LIGAR";}break;
  case IT_IRQ:if(group_on("irq")){ok=restore_group("irq");what="IRQ NOS NUCLEOS CERTOS DESLIGAR";}else{ok=do_irq();what="IRQ NOS NUCLEOS CERTOS LIGAR";}break;
  case IT_PERFIL:if(group_on("perfil")){ok=restore_group_perfil();what="PERFIL GLOBAL DESLIGAR";}else{ok=do_perfil();what="PERFIL GLOBAL LIGAR";}break;
  case IT_MODOLEVE:ok=do_preset(0);what="MODO LEVE";break;
  case IT_MODOMEDIO:ok=do_preset(1);what="MODO MEDIO";break;
  case IT_MODOPESADO:ok=do_preset(2);what="MODO PESADO";break;
  case IT_MODODIABLO:ok=do_preset(3);what="MODO DIABLO";break;
  case IT_EXTRAS:if(group_on("extras")){ok=restore_group("extras");what="EXTRAS LEVES GLOBAIS DESLIGAR";}else{ok=do_extras();what="EXTRAS LEVES GLOBAIS LIGAR";}break;
  case IT_AUDIOBUF:if(group_on("audiobuf")){ok=restore_group("audiobuf");what="AUDIO BUFFER MENOR DESLIGAR";}else{ok=do_audiobuf();what="AUDIO BUFFER MENOR LIGAR";}break;
  case IT_FSTRIM:ok=do_fstrim();what="FSTRIM MANUAL SD";break;
  case IT_TESTESD:ok=do_teste_sd();what="TESTE SD/RAM GLOBAL";break;
  case IT_ANIMACAO:ok=do_animacao_toggle();what=anim_on_pref()?"ANIMACAO DO MENU LIGAR":"ANIMACAO DO MENU DESLIGAR";break;
  default:
   if(item_blocked(g_sel)){snprintf(g_msg,sizeof g_msg,"%s",T("BLOQUEADO - NADA ESCRITO","BLOCKED - NOTHING WRITTEN","BLOQUEADO - NADA ESCRITO","ЗАБЛОКИРОВАНО - НИЧЕГО НЕ ЗАПИСАНО"));logmsg("[bloqueado] item de risco alto apenas explicativo; nada escrito");return;}
   what="OPCAO";break;
 }
 if(ok>0&&(area_of(g_sel)==AREA_PERIGOSA||area_of(g_sel)==AREA_DIABLO||g_page==AREA_DIABLO)&&strstr(what,"LIGAR"))g_danger_session=1;
 {char m[300];snprintf(m,sizeof m,"opcao %s executou, ok=%d; gerando relatorio...",what,ok);logmsg(m);}
 snapshot(&after);write_report(what,&before,&after,ok);
 monitor_log("depois da acao");
 snprintf(g_msg,sizeof g_msg,"%s: %s - %s RELATORIO.txt",item_name(g_sel),result_tr(),T("VEJA","SEE","MIRA","СМОТРИ"));logmsg(g_msg);
 if(g_sel==IT_TEMP||g_sel==IT_MONITOR)g_status=1;
}

static const char*simple_mode_name(int level){
 if(level==0)return item_name(IT_MODOLEVE);
 if(level==1)return item_name(IT_MODOMEDIO);
 if(level==2)return item_name(IT_MODOPESADO);
 return item_name(IT_MODODIABLO);
}
static void simple_activate_mode(int level){
 int current=mode_level_on();
 if(level<0||level>3)return;
 if(level>=2&&current<level&&g_danger_session){
  logmsg("[simples] trava anti-tudo: pesado/diablo ja ativado nesta abertura; saia, teste e reabra antes de subir de modo");
  snprintf(g_msg,sizeof g_msg,"%s",T("SAIA, TESTE E REABRA","EXIT, TEST AND REOPEN","SAL, PRUEBA Y REABRE","ВЫЙДИ, ПРОВЕРЬ И ОТКРОЙ СНОВА"));
  return;
 }
 if(current==level){
  g_sel=IT_RESTAURAR;g_page=AREA_CONFIG;g_page_sel[g_page]=g_sel;
  logmsg("[simples] modo ja ligado: desligando booster para nao deixar estado fantasma");
  activate();
  return;
 }
 if(current>level){
  snap_t before,after;g_action_detail[0]=0;g_action_changed=0;smart_reset();snapshot(&before);
  char m[300];snprintf(m,sizeof m,"[simples] baixando de %s para %s: restaura tudo e aplica so o modo escolhido, sem duplicar",simple_mode_name(current),simple_mode_name(level));logmsg(m);
  do_restore();
  int ok=do_preset(level);
  snapshot(&after);write_report(level==0?"MODO LEVE":level==1?"MODO MEDIO":"MODO PESADO",&before,&after,ok);
  monitor_log("depois do modo simples");
  snprintf(g_msg,sizeof g_msg,"%s: %s",simple_mode_name(level),result_tr());
  return;
 }
 g_sel=level==0?IT_MODOLEVE:level==1?IT_MODOMEDIO:level==2?IT_MODOPESADO:IT_MODODIABLO;
 g_page=area_of(g_sel);g_page_sel[g_page]=g_sel;
 {char m[300];snprintf(m,sizeof m,"[simples] ligando %s pela mesma escadinha do avancado; grupos ja ligados sao pulados",simple_mode_name(level));logmsg(m);}
 activate();
}
static void simple_activate_sel(void){
 if(g_simple_sel>=0&&g_simple_sel<=3){
  int level=g_simple_sel;
  if(level>=2&&mode_level_on()<level){g_simple_confirm=level;return;}
  simple_activate_mode(level);
 }else if(g_simple_sel>=4&&g_simple_sel<=7){
  int level=g_simple_sel-4;
  if(level>=2){g_simple_confirm=10+level;return;}
  logmsg("[simples] teste FPS focado do modo escolhido, um por modo sem duplicar");
  run_bench_mode(level);
 }else if(g_simple_sel==8){
  g_sel=IT_RESTAURAR;g_page=AREA_CONFIG;g_page_sel[g_page]=g_sel;activate();
 }else if(g_simple_sel==9){
  ui_save(UI_AVANCADO);g_page=AREA_CONFIG;g_sel=IT_INTERFACE;g_page_sel[g_page]=g_sel;
 }
}
static int ev_fds[8],ev_n;
static int g_btn_a=BTN_SOUTH,g_btn_b=BTN_EAST;
static int g_calib_step=0;
static int g_last_code=0;
static void input_init(void){DIR*d=opendir("/dev/input");if(!d)return;struct dirent*e;while((e=readdir(d))&&ev_n<8){if(strncmp(e->d_name,"event",5))continue;char p[300];snprintf(p,sizeof p,"/dev/input/%s",e->d_name);int fd=open(p,O_RDONLY|O_NONBLOCK);if(fd>=0){char name[128]="?";ioctl(fd,EVIOCGNAME(sizeof name),name);char m[500];snprintf(m,sizeof m,"[input] evdev %s nome=%s",p,name);logmsg(m);ev_fds[ev_n++]=fd;}}closedir(d);}
static void botoes_path(char*p,size_t n){snprintf(p,n,"%s/botoes.txt",g_data_dir);}
static void botoes_save(void){
 char p[1200];botoes_path(p,sizeof p);
 FILE*f=fopen(p,"w");
 if(f){fprintf(f,"a=%d\nb=%d\n",g_btn_a,g_btn_b);fflush(f);fsync(fileno(f));fclose(f);}
 char m[400];snprintf(m,sizeof m,"[botoes] calibrado: A=codigo %d B=codigo %d salvo em %s%s",
   g_btn_a,g_btn_b,p,f?"":" (FALHOU salvar; vale so nesta abertura)");logmsg(m);
}
static void botoes_load(void){
 const char*ea=getenv("BOOST_BTN_A"),*eb=getenv("BOOST_BTN_B");
 if(ea&&eb&&atoi(ea)>0&&atoi(eb)>0&&atoi(ea)!=atoi(eb)){
  g_btn_a=atoi(ea);g_btn_b=atoi(eb);
  char m[200];snprintf(m,sizeof m,"[botoes] A=%d B=%d vindos do ambiente",g_btn_a,g_btn_b);logmsg(m);
  return;
 }
 char md[256];model(md,sizeof md);

 if(strstr(md,"R36S Clone Type2")){
  g_btn_a=BTN_EAST;g_btn_b=BTN_SOUTH;
  logmsg("[botoes] R36S Clone Type2: padrao A=codigo 305 (EAST) B=codigo 304 (SOUTH), sem calibracao");
  return;
 }
 if(strstr(md,"RG35XX")||strstr(md,"Y3506_V03_20241104")){

  g_btn_a=BTN_SOUTH;g_btn_b=BTN_EAST;
  char m[300];snprintf(m,sizeof m,"[botoes] %.80s: padrao A=codigo 304 (SOUTH) B=codigo 305 (EAST), sem calibracao",md);logmsg(m);
  return;
 }
 char p[1200],buf[256];botoes_path(p,sizeof p);
 int a=0,b=0;
 if(readf(p,buf,sizeof buf)){
  char*s;
  if((s=strstr(buf,"a=")))a=atoi(s+2);
  if((s=strstr(buf,"b=")))b=atoi(s+2);
 }
 if(a>0&&b>0&&a!=b&&!getenv("BOOST_RECALIBRAR")){
  g_btn_a=a;g_btn_b=b;
  char m[400];snprintf(m,sizeof m,"[botoes] calibrado antes: A=codigo %d B=codigo %d (%s)",a,b,p);logmsg(m);
 }else{
  g_calib_step=1;
  logmsg("[botoes] sem calibracao salva; primeira abertura pede A e depois B");
 }
}
static int is_dpad_code(int code){
 return code==BTN_DPAD_UP||code==BTN_DPAD_DOWN||code==BTN_DPAD_LEFT||code==BTN_DPAD_RIGHT
     ||code==KEY_UP||code==KEY_DOWN||code==KEY_LEFT||code==KEY_RIGHT;
}

static int input_poll_raw(void){
 for(int i=0;i<ev_n;i++){struct input_event ev;while(read(ev_fds[i],&ev,sizeof ev)==(ssize_t)sizeof ev){
  if(ev.type==EV_KEY&&ev.value==1){g_last_code=ev.code;return ev.code;}
 }}
 return 0;
}

static int input_poll(void){
 for(int i=0;i<ev_n;i++){struct input_event ev;while(read(ev_fds[i],&ev,sizeof ev)==(ssize_t)sizeof ev){
  if(ev.type==EV_KEY&&ev.value==1){
   g_last_code=ev.code;
   if(ev.code==BTN_DPAD_UP||ev.code==KEY_UP)return 1;
   if(ev.code==BTN_DPAD_DOWN||ev.code==KEY_DOWN)return 2;
   if(ev.code==BTN_DPAD_LEFT||ev.code==KEY_LEFT)return 5;
   if(ev.code==BTN_DPAD_RIGHT||ev.code==KEY_RIGHT)return 6;
   if(ev.code==g_btn_a||ev.code==KEY_ENTER)return 3;
   if(ev.code==g_btn_b||ev.code==KEY_ESC)return 4;
  }
  if(ev.type==EV_ABS&&ev.code==ABS_HAT0Y){if(ev.value<0)return 1;if(ev.value>0)return 2;}
  if(ev.type==EV_ABS&&ev.code==ABS_HAT0X){if(ev.value<0)return 5;if(ev.value>0)return 6;}
 }}
 return 0;
}
static double bg_time(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec/1e9;}

static void draw_animated_bg(void){
 double t=bg_time();
 int diablo=(g_page==AREA_DIABLO)||(g_bench&&g_bench_mode==3);
 float ar,ag,ab;area_color(g_page,&ar,&ag,&ab);
 if(diablo){ar=1;ag=0.12f;ab=0.1f;}
 float pulse=anim_on_pref()?0.5f+0.5f*(float)sin(t*0.45):0.5f;
 for(int i=0;i<32;i++){
  float f=i/31.0f;
  float glow=anim_on_pref()?0.012f*(0.5f+0.5f*(float)sin(t*0.35+f*3.4f)):0;
  if(diablo)draw_quad(0,i*(g_h/32.0f),g_w,g_h/32.0f+1,0.008f+0.055f*f+glow,0.001f+0.004f*f,0.003f+0.006f*(1-f),1,0);
  else draw_quad(0,i*(g_h/32.0f),g_w,g_h/32.0f+1,
   0.008f+0.018f*(1-f)+ar*0.018f*pulse+glow,
   0.014f+0.026f*(1-f)+ag*0.014f*pulse,
   0.030f+0.045f*(1-f)+ab*0.020f*pulse,1,0);
 }
 if(!anim_on_pref())return;
 float sweep=fmodf((float)t*22.0f,900.0f)-180.0f;
 for(int i=0;i<18;i++){
  float a=0.028f*(1.0f-i/18.0f);
  draw_quad(sweep+i*7,0,7,g_h,ar,ag,ab,a,0);
 }
 for(int i=0;i<42;i++){
  unsigned h=(unsigned)(i*2654435761u);
  float speed=diablo?7.0f+(i%5)*2.2f:2.0f+(i%4)*1.1f;
  float x=fmodf((float)((h>>8)%640)+(float)t*(diablo?speed*0.22f:speed),640.0f);
  float y=diablo?480.0f-fmodf((float)((h>>20)%480)+(float)t*speed,480.0f)
                :(float)((h>>20)%480)+3.0f*(float)sin(t*0.5+i*1.7);
  float tw=0.30f+0.70f*(0.5f+0.5f*(float)sin(t*(1.0+(i%3)*0.35)+i*2.1));
  float sz=(i%7==0)?3.0f:2.0f;
  if(i%7==0){
   draw_quad(x-3,y+1,9,1,ar,ag,ab,0.16f*tw,0);
   draw_quad(x+1,y-3,1,9,ar,ag,ab,0.16f*tw,0);
  }
  draw_quad(x,y,sz,sz,diablo?1:0.65f+ar*0.35f,diablo?0.22f*tw:0.72f+ag*0.28f,diablo?0.14f*tw:0.85f+ab*0.15f,0.38f*tw,0);
 }
 float cx=520.0f+18.0f*(float)sin(t*0.18),cy=86.0f+10.0f*(float)cos(t*0.14);
 for(int i=0;i<44;i++){
  float a=(float)i/44.0f*6.2831853f+(float)t*0.10f;
  float x=cx+118.0f*(float)cos(a),y=cy+34.0f*(float)sin(a);
  if(x>4&&x<g_w-6&&y>4&&y<g_h-6)draw_quad(x,y,2,2,ar,ag,ab,0.13f+0.10f*(0.5f+0.5f*(float)sin(a*2+t)),0);
 }
}
static void draw_fit(float y,const char*txt,float maxw,float scale,float r,float g,float b){
 float w=text_width(txt,scale);
 if(w>maxw&&w>0)scale*=maxw/w;
 draw_text_centered(y,txt,scale,r,g,b);
}
static void draw_fit_at(float cx,float y,const char*txt,float maxw,float scale,float r,float g,float b){
 float w=text_width(txt,scale);
 if(w>maxw&&w>0){scale*=maxw/w;w=text_width(txt,scale);}
 draw_text(cx-w/2.0f,y,txt,scale,r,g,b);
}
static void draw_card(float x,float y,float w,float h,float ar,float ag,float ab){
 int diablo=(g_page==AREA_DIABLO)||(g_bench&&g_bench_mode==3);
 if(diablo){
  draw_quad(x,y,w,h,0,0,0,0.94f,0);
  draw_quad(x,y,w,4,0.85f,0.05f,0.04f,1,0);
  draw_quad(x,y+h-4,w,4,0.55f,0.03f,0.03f,1,0);
  draw_quad(x,y,3,h,0.7f,0.04f,0.04f,1,0);
  draw_quad(x+w-3,y,3,h,0.7f,0.04f,0.04f,1,0);
  return;
 }
 draw_quad(x,y,w,h,0.03f,0.045f,0.09f,0.90f,0);
 draw_quad(x,y,w,3,ar,ag,ab,1,0);
 draw_quad(x,y+h-3,w,3,0.16f,0.22f,0.34f,1,0);
}
static void draw_logo_small(float x,float y,float w){
 if(!g_logo_tex||g_logo_h<=0||g_logo_w<=0)return;
 float h=w*g_logo_h/g_logo_w;
 float ar,ag,ab;area_color(g_page,&ar,&ag,&ab);
 draw_quad(x-5,y-3,w+10,h+6,0,0,0,0.55f,0);
 draw_quad(x-6,y-4,w+12,h+8,0.01f,0.015f,0.035f,0.92f,0);
 draw_quad(x-6,y-4,w+12,2,ar,ag,ab,0.95f,0);
 draw_quad(x-6,y+h+2,w+12,2,ar*0.55f,ag*0.55f,ab*0.55f,0.9f,0);
 draw_quad(x-6,y-4,2,h+8,ar*0.7f,ag*0.7f,ab*0.7f,0.9f,0);
 draw_quad(x+w+4,y-4,2,h+8,ar*0.7f,ag*0.7f,ab*0.7f,0.9f,0);
 draw_quad(x,y,w,h,1,1,1,1,1);
}

static void draw_menu_page(int page,int sel,float xoff,float squeeze,float shade){
 float ar,ag,ab;area_color(page,&ar,&ag,&ab);

 float px=320+(40-320)*squeeze+xoff,pw=560*squeeze;
 float ph=258*(0.82f+0.18f*squeeze),py=257-ph/2;

 draw_quad(px+10,py+12,pw,ph,0,0,0,0.45f,0);
 float side_w=(1-squeeze)*90;
 if(side_w>2){
  float sx=g_cube_dir>0?px+pw:px-side_w;
  draw_quad(sx,py+8,side_w,ph-16,ar*0.28f*shade,ag*0.28f*shade,ab*0.28f*shade,1,0);
  draw_quad(g_cube_dir>0?sx:sx+side_w-3,py+8,3,ph-16,ar*shade,ag*shade,ab*shade,1,0);
 }
 if(page==AREA_DIABLO)draw_quad(px,py,pw,ph,0,0,0,0.94f,0);else draw_quad(px,py,pw,ph,0.025f*shade,0.04f*shade,0.08f*shade,0.92f,0);
 draw_quad(px,py,pw,3,ar*shade,ag*shade,ab*shade,1,0);
 draw_quad(px,py,3,ph,ar*0.7f*shade,ag*0.7f*shade,ab*0.7f*shade,1,0);
 draw_quad(px+pw-3,py,3,ph,ar*0.7f*shade,ag*0.7f*shade,ab*0.7f*shade,1,0);
 int n=page_count(page),visible=6;
 int pos=(page==g_page)?page_pos_of(page,sel):page_pos_of(page,g_page_sel[page]);
 int top=g_page_top[page];
 if(pos<top)top=pos;
 if(pos>=top+visible)top=pos-visible+1;
 if(top>n-visible)top=n-visible;
 if(top<0)top=0;
 g_page_top[page]=top;
 for(int vi=0;vi<visible&&top+vi<n;vi++){
  int i=page_item(page,top+vi);
  float y=142+vi*40;
  float rx=320+(56-320)*squeeze+xoff,rw=528*squeeze;
  if(i==sel){
   if(page==AREA_DIABLO){draw_quad(rx,y-7,rw,36,0.28f*shade,0.015f*shade,0.015f*shade,1,0);draw_quad(rx,y-7,7,36,1*shade,0.1f*shade,0.08f*shade,1,0);}
   else{draw_quad(rx,y-7,rw,36,ar*0.32f*shade,ag*0.32f*shade,ab*0.32f*shade,1,0);draw_quad(rx,y-7,7,36,ar*shade,ag*shade,ab*shade,1,0);}
  }
  float tx=320+(84-320)*squeeze+xoff;
  float name_scale=3.9f*squeeze;
  float name_w=text_width(item_name(i),name_scale);
  if(name_w>392*squeeze&&name_w>0)name_scale*=392*squeeze/name_w;
  draw_text(tx,y,item_name(i),name_scale,
   (i==sel?1:0.82f)*shade,(i==sel?1:0.86f)*shade,(i==sel?1:0.92f)*shade);
  int on=item_is_on(i);
  float sx=320+(492-320)*squeeze+xoff;
  if(i==IT_VOLUME){char vb[32];snprintf(vb,sizeof vb,"[%d%%]",music_volume());draw_text(sx,y,vb,3.9f*squeeze,0.95f*shade,0.9f*shade,0.55f*shade);}
  else if(i==IT_IDIOMA){char vb[32];snprintf(vb,sizeof vb,"[%s]",g_lang==LANG_PT?"PT":g_lang==LANG_EN?"EN":g_lang==LANG_ES?"ES":"RU");draw_text(sx,y,vb,3.9f*squeeze,0.95f*shade,0.9f*shade,0.55f*shade);}
  else if(i==IT_INTERFACE){draw_text(sx,y,g_ui_mode==UI_SIMPLES?"[S]":"[A]",3.9f*squeeze,0.95f*shade,0.9f*shade,0.55f*shade);}
  else if(on>=0)draw_text(sx,y,on?"[ON]":"[OFF]",3.9f*squeeze,(page==AREA_DIABLO&&on?1:(on?0.35f:0.65f))*shade,(page==AREA_DIABLO&&on?0.25f:(on?0.95f:0.7f))*shade,(page==AREA_DIABLO&&on?0.2f:(on?0.5f:0.75f))*shade);
 }
 if(top>0)draw_text(320+(300-320)*squeeze+xoff,130,"^",3.4f*squeeze,ar*shade,ag*shade,ab*shade);
 if(top+visible<n)draw_text(320+(300-320)*squeeze+xoff,366,"v",3.4f*squeeze,ar*shade,ag*shade,ab*shade);
}
static void draw(void){
 p_glViewport(0,0,g_w,g_h);p_glClearColor(0.02f,0.02f,0.05f,1);p_glClear(GL_COLOR_BUFFER_BIT_);
 p_glEnable(GL_BLEND_);p_glBlendFunc(GL_SRC_ALPHA_,GL_ONE_MINUS_SRC_ALPHA_);
 p_glUseProgram(g_prog);
 draw_animated_bg();
 char m[256];model(m,sizeof m);
 if(g_lang_screen&&!g_calib_step){
  static const char*names[NLANG]={"PORTUGUES (BRASIL)","ENGLISH","ESPANOL","РУССКИЙ"};
  draw_card(24,20,g_w-48,g_h-40,0.45f,0.8f,1);
  draw_fit(54,T("ESCOLHA O IDIOMA","CHOOSE LANGUAGE","ELIGE EL IDIOMA","ВЫБЕРИ ЯЗЫК"),540,5.0f,0.55f,0.85f,1);
  draw_fit(104,"IDIOMA / LANGUAGE / ЯЗЫК",540,3.0f,0.8f,0.85f,0.9f);
  for(int i=0;i<NLANG;i++){
   float y=154+i*58;
   if(i==g_lang_sel){draw_quad(92,y-10,456,46,0.14f,0.3f,0.42f,1,0);draw_quad(92,y-10,7,46,0.45f,0.85f,1,1,0);}
   draw_text_centered(y,names[i],4.4f,i==g_lang_sel?1:0.82f,i==g_lang_sel?1:0.86f,i==g_lang_sel?1:0.92f);
  }
  draw_fit_at(258,402,T("CIMA/BAIXO ESCOLHE   A CONFIRMA   B VOLTA","UP/DOWN CHOOSE   A CONFIRM   B BACK","ARRIBA/ABAJO ELIGE   A CONFIRMA   B VUELVE","ВВЕРХ/ВНИЗ ВЫБОР   A ДА   B НАЗАД"),452,3.0f,1,1,1);
  draw_logo_small(512,406,100);
  return;
 }
 if(g_ui_screen&&!g_calib_step){
  draw_card(24,20,g_w-48,g_h-40,0.45f,0.8f,1);
  draw_fit(54,T("COMO VOCE QUER USAR?","HOW DO YOU WANT TO USE IT?","COMO QUIERES USARLO?","КАК ХОЧЕШЬ ИСПОЛЬЗОВАТЬ?"),540,4.6f,0.55f,0.85f,1);
  const char*names[2]={T("SIMPLES","SIMPLE","SIMPLE","ПРОСТОЙ"),T("AVANCADO","ADVANCED","AVANZADA","РАСШИРЕННЫЙ")};
  const char*desc[2]={T("SO OS MODOS, LIGA E DESLIGA","ONLY MODES, ON AND OFF","SOLO MODOS, ENCENDER Y APAGAR","ТОЛЬКО РЕЖИМЫ, ВКЛ И ВЫКЛ"),T("TODOS OS MENUS E AJUSTES","ALL MENUS AND SETTINGS","TODOS LOS MENUS Y AJUSTES","ВСЕ МЕНЮ И НАСТРОЙКИ")};
  for(int i=0;i<2;i++){
   float y=150+i*104;
   if(i==g_ui_sel){draw_quad(72,y-14,496,88,i==0?0.08f:0.14f,i==0?0.3f:0.22f,i==0?0.16f:0.42f,1,0);draw_quad(72,y-14,7,88,i==0?0.35f:0.45f,i==0?0.95f:0.85f,i==0?0.5f:1,1,0);}
   draw_text_centered(y,names[i],5.2f,i==g_ui_sel?1:0.82f,i==g_ui_sel?1:0.86f,i==g_ui_sel?1:0.92f);
   draw_fit(y+44,desc[i],500,3.0f,0.78f,0.83f,0.9f);
  }
  draw_fit_at(258,402,T("CIMA/BAIXO ESCOLHE   A CONFIRMA   B VOLTA","UP/DOWN CHOOSE   A CONFIRM   B BACK","ARRIBA/ABAJO ELIGE   A CONFIRMA   B VUELVE","ВВЕРХ/ВНИЗ ВЫБОР   A ДА   B НАЗАД"),452,3.0f,1,1,1);
  draw_logo_small(512,406,100);
  return;
 }
 if(g_ui_mode==UI_SIMPLES&&!g_intro&&!g_explain&&!g_volume_screen&&!g_bench&&!g_status&&!g_calib_step){
  int current=mode_level_on();
  int diablo=current==3||g_simple_sel==3||g_simple_sel==7||g_simple_confirm==3||g_simple_confirm==13;
  if(diablo){draw_quad(0,0,g_w,g_h,0.03f,0,0,0.55f,0);}
  draw_card(16,14,g_w-32,g_h-28,diablo?1:0.35f,diablo?0.12f:0.95f,diablo?0.1f:0.5f);
  draw_fit(28,T("BOOSTER PORTS / EMULADORES V1.0","BOOSTER PORTS / EMULATORS V1.0","BOOSTER PORTS / EMULADORES V1.0","BOOSTER PORTS / ЭМУЛЯТОРЫ V1.0"),540,4.0f,1,diablo?0.82f:1,diablo?0.8f:1);
  draw_fit(64,T("MODO SIMPLES","SIMPLE MODE","MODO SIMPLE","ПРОСТОЙ РЕЖИМ"),540,3.4f,diablo?1:0.35f,diablo?0.35f:0.95f,diablo?0.3f:0.5f);
  if(g_simple_confirm>=0){
   draw_fit(132,g_simple_confirm>=10?item_name(g_simple_confirm==12?IT_FPSPESADO:IT_FPSDIABLO):simple_mode_name(g_simple_confirm),520,5.0f,1,0.45f,0.35f);
   draw_fit(190,T("ESQUENTA, GASTA BATERIA","MORE HEAT AND BATTERY USE","CALIENTA Y GASTA BATERIA","НАГРЕВ И РАСХОД БАТАРЕИ"),520,3.8f,1,1,1);
   draw_fit(232,T("E PODE TRAVAR. UM POR VEZ.","AND MAY FREEZE. ONE AT A TIME.","Y PUEDE TRABARSE. UNO POR VEZ.","И МОЖЕТ ЗАВИСНУТЬ. ПО ОДНОМУ."),520,3.8f,1,1,1);
   draw_fit(282,T("LIGA UM ITEM POR VEZ, COM CONFERENCIA.","TURNS ON ONE ITEM AT A TIME, CHECKED.","ENCIENDE UNO POR VEZ, COMPROBADO.","ВКЛЮЧАЕТ ПО ОДНОМУ, С ПРОВЕРКОЙ."),520,3.2f,0.78f,0.83f,0.9f);
   draw_fit_at(258,398,T("A LIGA      B CANCELA","A TURN ON      B CANCEL","A ENCIENDE      B CANCELA","A ВКЛЮЧИТЬ      B ОТМЕНА"),452,3.8f,1,1,1);
   draw_logo_small(512,406,100);
   return;
  }
  const char*rows[10]={simple_mode_name(0),simple_mode_name(1),simple_mode_name(2),simple_mode_name(3),item_name(IT_FPSLEVE),item_name(IT_FPSMEDIO),item_name(IT_FPSPESADO),item_name(IT_FPSDIABLO),item_name(IT_RESTAURAR),T("MENU AVANCADO","ADVANCED MENU","MENU AVANZADO","РАСШИРЕННОЕ МЕНЮ")};
  float colors[10][3]={{0.35f,0.95f,0.5f},{1,0.78f,0.3f},{1,0.42f,0.38f},{1,0.12f,0.1f},{0.35f,0.95f,0.5f},{1,0.78f,0.3f},{1,0.42f,0.38f},{1,0.12f,0.1f},{0.45f,0.8f,1},{0.65f,0.7f,0.9f}};
  for(int i=0;i<10;i++){
   float y=92+i*31;
   if(i==g_simple_sel){draw_quad(48,y-7,544,29,colors[i][0]*0.28f,colors[i][1]*0.28f,colors[i][2]*0.28f,1,0);draw_quad(48,y-7,7,29,colors[i][0],colors[i][1],colors[i][2],1,0);}
   float sc=3.55f;float w=text_width(rows[i],sc);if(w>390)sc*=390/w;
   draw_text(76,y,rows[i],sc,i==g_simple_sel?1:0.84f,i==g_simple_sel?1:0.88f,i==g_simple_sel?1:0.94f);
   if(i<=3)draw_text(492,y,current==i?"[ON]":"[OFF]",3.55f,current==i?colors[i][0]:0.65f,current==i?colors[i][1]:0.7f,current==i?colors[i][2]:0.75f);
   else if(i==8)draw_text(492,y,state_any()?"[ON]":"[OFF]",3.55f,state_any()?0.45f:0.65f,state_any()?0.8f:0.7f,state_any()?1:0.75f);
  }
  const char*desc[10]={
   T("Seguro. Bom para comecar.","Safe. Good to start.","Seguro. Bueno para empezar.","Безопасно. Хорошее начало."),
   T("Equilibrio entre ganho e calor.","Balance of gain and heat.","Equilibrio entre ganancia y calor.","Баланс прироста и нагрева."),
   T("Libera o teto da tabela. Esquenta mais.","Unlocks the table limit. More heat.","Libera el limite de la tabla. Calienta mas.","Открывает лимит таблицы. Больше нагрев."),
   T("Maximo. Mais calor e bateria.","Maximum. More heat and battery use.","Maximo. Mas calor y bateria.","Максимум. Больше нагрев и расход."),
   T("Mede o ganho do modo leve.","Measures light mode gain.","Mide la ganancia del modo ligero.","Замер прироста лёгкого режима."),
   T("Mede o ganho do modo medio.","Measures medium mode gain.","Mide la ganancia del modo medio.","Замер прироста среднего режима."),
   T("Mede o ganho do modo pesado.","Measures heavy mode gain.","Mide la ganancia del modo pesado.","Замер прироста тяжёлого режима."),
   T("Mede o teto do modo diablo.","Measures diablo mode limit.","Mide el limite del modo diablo.","Замер предела режима diablo."),
   T("Volta tudo ao original.","Restores everything to original.","Vuelve todo al original.","Возвращает всё к оригиналу."),
   T("Todos os ajustes, item por item.","Every setting, item by item.","Todos los ajustes, item por item.","Все настройки, по одному пункту.")};
  draw_fit_at(258,384,desc[g_simple_sel],452,3.0f,0.88f,0.92f,0.98f);
  draw_fit_at(258,408,g_msg,452,2.7f,0.95f,0.9f,0.55f);
  draw_fit_at(258,432,T("CIMA/BAIXO ESCOLHE   A LIGA/DESLIGA   B SAI","UP/DOWN CHOOSE   A ON/OFF   B EXIT","ARRIBA/ABAJO ELIGE   A ENC/APAG   B SALE","ВВЕРХ/ВНИЗ ВЫБОР   A ВКЛ/ВЫКЛ   B ВЫХОД"),452,2.7f,0.7f,0.76f,0.86f);
  draw_logo_small(512,406,100);
  return;
 }
 if(g_calib_step){
  draw_card(24,20,g_w-48,g_h-40,0.45f,0.8f,1);
  draw_text_centered(70,T("BOTOES","BUTTONS","BOTONES","КНОПКИ"),5,0.55f,0.85f,1);
  draw_text_centered(160,g_calib_step==1?T("APERTE O BOTAO A","PRESS BUTTON A","PULSA EL BOTON A","НАЖМИ КНОПКУ A"):T("APERTE O BOTAO B","PRESS BUTTON B","PULSA EL BOTON B","НАЖМИ КНОПКУ B"),5.4f,1,1,1);
  draw_text_centered(228,g_calib_step==1?T("BOTAO DE CONFIRMAR","CONFIRM BUTTON","BOTON DE CONFIRMAR","КНОПКА ПОДТВЕРЖДЕНИЯ"):T("BOTAO DE VOLTAR","BACK BUTTON","BOTON DE VOLVER","КНОПКА НАЗАД"),3.2f,0.8f,0.85f,0.9f);
  draw_text_centered(300,T("SO NA PRIMEIRA ABERTURA","FIRST LAUNCH ONLY","SOLO AL PRIMER INICIO","ТОЛЬКО ПРИ ПЕРВОМ ЗАПУСКЕ"),3.4f,0.35f,0.95f,0.5f);
  draw_text_centered(348,T("START USA O PADRAO","START USES DEFAULT","START USA EL DEFECTO","START - ПО УМОЛЧАНИЮ"),3.0f,0.65f,0.7f,0.8f);
  draw_logo_small(512,406,100);
  return;
 }
 if(g_intro){

  draw_card(16,14,g_w-32,g_h-28,1,0.78f,0.3f);
  draw_text_centered(36,T("ANTES DE USAR","BEFORE USE","ANTES DE USAR","ПЕРЕД ИСПОЛЬЗОВАНИЕМ"),5.2f,1,0.85f,0.4f);
  draw_quad(48,86,g_w-96,2,1,0.78f,0.3f,0.9f,0);
  draw_fit(112,T("NAO LIGUE TUDO DE UMA VEZ","DO NOT TURN ON EVERYTHING AT ONCE","NO ENCIENDAS TODO DE UNA VEZ","НЕ ВКЛЮЧАЙ ВСЁ СРАЗУ"),560,3.8f,1,0.62f,0.52f);
  draw_fit(156,T("MEDIO E PESADO: UM POR VEZ","MEDIUM AND HEAVY: ONE AT A TIME","MEDIO Y PESADO: UNO POR VEZ","СРЕДНИЙ И ТЯЖЁЛЫЙ: ПО ОДНОМУ"),560,3.6f,1,1,1);
  draw_fit(196,T("SAIA, TESTE NO JOGO, DEPOIS OUTRO","EXIT, TEST IN GAME, THEN ANOTHER","SAL, PRUEBA EN EL JUEGO, LUEGO OTRO","ВЫЙДИ, ПРОВЕРЬ В ИГРЕ, ПОТОМ ЕЩЁ"),560,3.6f,0.55f,0.98f,0.65f);
  draw_fit(236,T("SEGURA TAMBEM PEDE TESTE.","SAFE ITEMS ALSO NEED TESTING.","SEGURO TAMBIEN PIDE PRUEBA.","БЕЗОПАСНЫЕ ТОЖЕ НУЖНО ПРОВЕРЯТЬ."),560,3.6f,0.55f,0.98f,0.65f);
  draw_fit(282,T("SE TRAVAR OU DER TELA CINZA,","IF IT FREEZES OR SHOWS A GRAY SCREEN,","SI SE TRABA O DA PANTALLA GRIS,","ЕСЛИ ЗАВИСНЕТ ИЛИ БУДЕТ СЕРЫЙ ЭКРАН,"),560,3.4f,0.9f,0.93f,0.98f);
  draw_fit(318,T("REINICIE E NAO REPITA.","RESTART AND DO NOT REPEAT.","REINICIA Y NO REPITAS.","ПЕРЕЗАГРУЗИ И НЕ ПОВТОРЯЙ."),560,3.4f,0.9f,0.93f,0.98f);
  draw_fit(352,T("AO SAIR, NADA DESLIGA.","ON EXIT, NOTHING TURNS OFF.","AL SALIR, NADA SE APAGA.","ПРИ ВЫХОДЕ НИЧЕГО НЕ ВЫКЛЮЧАЕТСЯ."),560,3.3f,0.65f,0.85f,1);
  draw_fit(382,T("O BOOST FICA LIGADO PARA O JOGO.","BOOST STAYS ON FOR THE GAME.","EL BOOST QUEDA PARA EL JUEGO.","BOOST ОСТАЁТСЯ ДЛЯ ИГРЫ."),560,3.3f,0.65f,0.85f,1);
  draw_quad(48,404,g_w-96,2,0.16f,0.22f,0.34f,1,0);
  draw_text_centered(420,T("A CONTINUA      B SAI","A CONTINUE      B EXIT","A SIGUE      B SALE","A ДАЛЕЕ      B ВЫХОД"),4.0f,1,1,1);
  return;
 }
 if(g_explain){

  float ar,ag,ab;area_color(g_page,&ar,&ag,&ab);
  draw_card(16,14,g_w-32,g_h-28,ar,ag,ab);
  char lines[48][160];int nl=explain_lines(lines,48);
  int visible=5;
  int maxscroll=nl>visible?nl-visible:0;
  if(g_explain_scroll>maxscroll)g_explain_scroll=maxscroll;
  if(g_explain_scroll<0)g_explain_scroll=0;
  int danger=item_blocked(g_sel)||g_page==AREA_PERIGOSA||g_page==AREA_DIABLO||g_sel==IT_ZRAMEXTRA;
  draw_text_centered(34,area_name(g_page),3.4f,ar,ag,ab);
  draw_text_centered(68,danger?T("LEIA ANTES","READ FIRST","LEE ANTES","СНАЧАЛА ПРОЧИТАЙ"):T("ANTES DE LIGAR","BEFORE TURNING ON","ANTES DE ENCENDER","ПЕРЕД ВКЛЮЧЕНИЕМ"),4.6f,danger?1:0.55f,danger?0.45f:0.85f,danger?0.35f:1);
  draw_fit(106,item_name(g_sel),540,4.0f,1,1,1);
  draw_quad(48,140,g_w-96,2,ar,ag,ab,0.9f,0);
  for(int i=0;i<visible&&g_explain_scroll+i<nl;i++){
   const char*ln=lines[g_explain_scroll+i];
   float r=0.9f,gc=0.93f,b=0.98f;
   const char*gainp=T("GANHO","GAIN","GANANCIA","ПРИРОСТ");
   const char*riskp=T("RISCO","RISK","RIESGO","РИСК");
   const char*blockp=T("BLOQUEADO","BLOCKED","BLOQUEADO","ЗАБЛОКИРОВАНО");
   if(!strncmp(ln,gainp,strlen(gainp))){r=0.95f;gc=0.9f;b=0.55f;}
   else if(!strncmp(ln,riskp,strlen(riskp))||!strncmp(ln,blockp,strlen(blockp))){r=1;gc=0.62f;b=0.52f;}
   draw_text(48,158+i*42,ln,3.1f,r,gc,b);
  }
  if(nl>visible){
   char pos[64];snprintf(pos,sizeof pos,"%d/%d",g_explain_scroll+1,maxscroll+1);
   draw_text(552,34,pos,3.2f,0.75f,0.8f,0.9f);
   draw_text_centered(382,T("D-PAD ROLA O TEXTO","D-PAD SCROLLS TEXT","D-PAD MUEVE EL TEXTO","D-PAD ЛИСТАЕТ ТЕКСТ"),3.0f,0.35f,0.95f,0.5f);
  }
  draw_quad(48,414,g_w-96,2,0.16f,0.22f,0.34f,1,0);
  draw_fit_at(258,426,item_blocked(g_sel)?T("A/B VOLTA","A/B BACK","A/B VUELVE","A/B НАЗАД"):T("A CONFIRMA      B CANCELA","A CONFIRM      B CANCEL","A CONFIRMA      B CANCELA","A ДА      B ОТМЕНА"),452,3.8f,1,1,1);
  draw_logo_small(512,406,100);
  return;
 }
 if(g_volume_screen){
  draw_card(24,20,g_w-48,g_h-40,0.45f,0.8f,1);
  int vol=music_volume();char vb[64];snprintf(vb,sizeof vb,"%d%%",vol);
  draw_text_centered(70,item_name(IT_VOLUME),5.2f,0.55f,0.85f,1);
  draw_text_centered(140,vb,8,1,1,1);
  draw_quad(120,240,400,30,0.2f,0.25f,0.35f,1,0);
  draw_quad(120,240,400.0f*vol/100.0f,30,0.35f,0.95f,0.5f,1,0);
  draw_text_centered(306,T("D-PAD ESQUERDA / DIREITA","D-PAD LEFT / RIGHT","D-PAD IZQUIERDA / DERECHA","D-PAD ВЛЕВО / ВПРАВО"),3.6f,0.85f,0.9f,0.95f);
  draw_text_centered(348,T("DE 10 EM 10. SALVA NA HORA.","BY 10. SAVES AT ONCE.","DE 10 EN 10. GUARDA AL MOMENTO.","ПО 10. СОХРАНЯЕТ СРАЗУ."),3.0f,0.75f,0.8f,0.9f);
  draw_text_centered(404,T("A OU B VOLTA","A OR B GOES BACK","A O B VUELVE","A ИЛИ B НАЗАД"),4.0f,1,1,1);
  return;
 }
 if(g_bench){
  draw_card(16,14,g_w-32,g_h-28,g_bench_mode==3?1:(g_bench_bruto?1:0.35f),g_bench_mode==3?0.1f:(g_bench_bruto?0.42f:0.95f),g_bench_mode==3?0.08f:(g_bench_bruto?0.38f:0.5f));
  double gain=g_bench_before_fps>0?(g_bench_after_fps-g_bench_before_fps)/g_bench_before_fps*100.0:0;
  char l1[160],l2[160],l3[160];
  snprintf(l1,sizeof l1,"%s:  %.0f FPS  (%.1f MS)",T("ANTES","BEFORE","ANTES","ДО"),g_bench_before_fps,g_bench_before_ms);
  snprintf(l2,sizeof l2,"%s: %.0f FPS  (%.1f MS)",T("DEPOIS","AFTER","DESPUES","ПОСЛЕ"),g_bench_after_fps,g_bench_after_ms);
  snprintf(l3,sizeof l3,"%s: %+.1f%%",T("GANHO","GAIN","GANANCIA","ПРИРОСТ"),gain);
  {char bt[90];snprintf(bt,sizeof bt,"%s %s FPS %s",T("RESULTADO","RESULT","RESULTADO","РЕЗУЛЬТАТ"),T("TESTE","TEST","PRUEBA","ТЕСТ"),bench_mode_name());draw_fit(40,bt,560,4.8f,g_bench_bruto?1:0.55f,g_bench_bruto?0.5f:0.85f,g_bench_bruto?0.45f:1);}
  draw_text_centered(92,l1,4.2f,1,1,1);
  draw_text_centered(132,l2,4.2f,0.35f,0.95f,0.5f);
  draw_text_centered(172,l3,6.2f,0.95f,0.9f,0.55f);
  {char bt[160];if(g_bench_thermal_abort)snprintf(bt,sizeof bt,"%s",T("TRAVA TERMICA PAROU O TESTE","THERMAL LIMIT STOPPED TEST","LIMITE TERMICO PARO LA PRUEBA","ТЕПЛОВОЙ ЛИМИТ ОСТАНОВИЛ ТЕСТ"));else snprintf(bt,sizeof bt,"%s: %s %s",T("DEPOIS","AFTER","DESPUES","ПОСЛЕ"),T("MODO","MODE","MODO","РЕЖИМ"),bench_mode_name());draw_fit(222,bt,560,3.0f,0.8f,0.85f,0.92f);}
  draw_fit(258,T("CENA DO APP, NAO DE UM JOGO","APP SCENE, NOT A GAME","ESCENA DEL APP, NO UN JUEGO","СЦЕНА ПРИЛОЖЕНИЯ, НЕ ИГРА"),560,2.9f,0.55f,0.98f,0.65f);
  draw_fit(288,T("ANTES: ORIGINAL. DEPOIS: ESTE MODO.","BEFORE: ORIGINAL. AFTER: THIS MODE.","ANTES: ORIGINAL. DESPUES: ESTE MODO.","ДО: ОРИГИНАЛ. ПОСЛЕ: ЭТОТ РЕЖИМ."),560,2.9f,0.9f,0.93f,0.98f);
  draw_fit(318,T("OS PESADOS VOLTAM AO FIM DO TESTE","HEAVY SETTINGS RETURN AFTER TEST","LOS PESADOS VUELVEN AL FIN","ТЯЖЁЛЫЕ НАСТРОЙКИ ВЕРНУТСЯ ПОСЛЕ ТЕСТА"),560,2.9f,0.9f,0.93f,0.98f);
  draw_fit(348,T("TRAVA TERMICA: 75 C","THERMAL LIMIT: 75 C","LIMITE TERMICO: 75 C","ТЕПЛОВОЙ ЛИМИТ: 75 C"),560,2.9f,1,0.85f,0.4f);
  draw_fit(378,T("CONFIRA NO JOGO","CHECK IN GAME","REVISA EN EL JUEGO","ПРОВЕРЬ В ИГРЕ"),560,2.9f,0.9f,0.93f,0.98f);
  draw_text_centered(424,T("B VOLTA","B BACK","B VUELVE","B НАЗАД"),3.8f,0.85f,0.9f,0.95f);
  return;
 }
 if(g_status){
  draw_card(16,14,g_w-32,g_h-28,0.45f,0.8f,1);
  draw_text_centered(36,item_name(IT_STATUS),4.8f,0.55f,0.85f,1);
  char cpu[64],gpu[64],swap[64],p[1200];
  first_glob_val("/sys/devices/system/cpu/cpu*/cpufreq/scaling_governor",cpu,sizeof cpu);
  first_glob_val("/sys/class/devfreq/*gpu*/governor",gpu,sizeof gpu);
  snprintf(p,sizeof p,"%s/proc/sys/vm/swappiness",g_root);if(!readf(p,swap,sizeof swap))snprintf(swap,sizeof swap,"-");
  snap_t sn;snapshot(&sn);char gpu_freq[64];fmt_mhz(gpu_freq,sizeof gpu_freq,sn.gpu_cur_hz);
  const char*labels[]={T("APARELHO","DEVICE","APARATO","УСТРОЙСТВО"),"CPU",T("CPU FREQ","CPU FREQ","CPU FREC","ЧАСТОТА CPU"),"GPU",T("GPU FREQ","GPU FREQ","GPU FREC","ЧАСТОТА GPU"),"SWAP/ZRAM",T("MEM LIVRE","FREE MEM","MEM LIBRE","СВОБОДНАЯ ПАМЯТЬ"),T("DISCO/IO","DISK/IO","DISCO/IO","ДИСК/IO"),T("TEMP","TEMP","TEMP","ТЕМП"),T("SERVICOS","SERVICES","SERVICIOS","СЛУЖБЫ"),"MAX MAP","OS/BOOST"};
  char vals[12][256];snprintf(vals[0],256,"%.26s",m);snprintf(vals[1],256,"%s",cpu);
  snprintf(vals[2],256,"%lld MHZ (MIN %lld MAX %lld %s %lld)",(sn.cpu_cur_khz+500)/1000,(sn.cpu_min_khz+500)/1000,(sn.cpu_max_khz+500)/1000,T("TABELA","TABLE","TABLA","ТАБЛИЦА"),(sn.cpu_avail_max_khz+500)/1000);
  snprintf(vals[3],256,"%s",gpu);
  snprintf(vals[4],256,"%s%s",gpu_freq,sn.gpu_at_max?T(" (PISO MAX)"," (FLOOR MAX)"," (PISO MAX)"," (МИН МАКС)"):"");
  snprintf(vals[5],256,"swapiness %s / %.18s",swap,sn.zram);
  snprintf(vals[6],256,"%ld MB",memavail_kb()/1024);
  snprintf(vals[7],256,"%.26s",sn.io);
  snprintf(vals[8],256,"%.26s",sn.thermal);
  snprintf(vals[9],256,"%.26s",sn.services);
  snprintf(vals[10],256,"%s  PAGE-CLUSTER %s",sn.maxmap,sn.pagecluster);
  snprintf(vals[11],256,"%s / %s",detect_device()->os,boost_on()?"BOOST ON":"BOOST OFF");
  for(int i=0;i<12;i++){
   float y=86+i*27;
   draw_text(44,y,labels[i],3.2f,0.62f,0.82f,0.95f);
   float sc=2.8f;float w=text_width(vals[i],sc);if(w>380)sc*=380/w;
   draw_text(196,y,vals[i],sc,1,1,1);
  }
  draw_fit(420,T("B VOLTA","B BACK","B VUELVE","B НАЗАД"),560,3.2f,0.95f,0.9f,0.55f);
  return;
 }

 float ar,ag,ab;area_color(g_page,&ar,&ag,&ab);
 draw_card(16,14,g_w-32,g_h-28,ar,ag,ab);
 draw_fit(28,T("BOOSTER PORTS / EMULADORES V1.0","BOOSTER PORTS / EMULATORS V1.0","BOOSTER PORTS / EMULADORES V1.0","BOOSTER PORTS / ЭМУЛЯТОРЫ V1.0"),540,4.0f,1,g_page==AREA_DIABLO?0.82f:1,g_page==AREA_DIABLO?0.8f:1);
 char line[320];snprintf(line,sizeof line,"%.34s  BOOST:%s",m,boost_on()?T("LIGADO","ON","ENCENDIDO","ВКЛЮЧЁН"):T("DESLIGADO","OFF","APAGADO","ВЫКЛЮЧЕН"));
 draw_fit(66,line,520,2.9f,0.78f,0.83f,0.9f);
 char tab[160];snprintf(tab,sizeof tab,"< %s   %s   %d/%d >",T("DIRECIONAL","D-PAD","DIRECCIONAL","D-PAD"),area_name(g_page),g_page+1,NPAGES);
 draw_fit(94,tab,560,3.8f,ar,ag,ab);
 for(int i=0;i<NPAGES;i++){
  float cr,cg,cb;area_color(i,&cr,&cg,&cb);
  float cx=320-(NPAGES*22)/2+i*22;
  draw_quad(cx,122,i==g_page?16:10,6,cr,cg,cb,i==g_page?1:0.45f,0);
 }
 double t=cube_now()-g_cube_start;
 if(t<0.45&&g_page_from!=g_page){

  float pr=(float)(t/0.45);
  if(pr<0.5f){
   float q=pr*2,e=q*q*(3-2*q);
   draw_menu_page(g_page_from,g_page_sel[g_page_from],-e*210*g_cube_dir,1-0.88f*e,1-0.45f*e);
  }else{
   float q=(pr-0.5f)*2,e=q*q*(3-2*q);
   draw_menu_page(g_page,g_sel,(1-e)*210*g_cube_dir,0.12f+0.88f*e,0.55f+0.45f*e);
  }
 }else{
  draw_menu_page(g_page,g_sel,0,1,1);
 }
 draw_fit_at(258,398,g_msg,452,2.9f,0.95f,0.9f,0.55f);
 draw_fit_at(258,430,T("ESQ/DIR PAGINA   CIMA/BAIXO ESCOLHE   A ABRE   B SAI","LEFT/RIGHT PAGE   UP/DOWN CHOOSE   A OPEN   B EXIT","IZQ/DER PAGINA   ARRIBA/ABAJO ELIGE   A ABRE   B SALE","ВЛЕВО/ВПРАВО СТРАНИЦА   ВВЕРХ/ВНИЗ ВЫБОР   A ОТКРЫТЬ   B ВЫХОД"),452,2.8f,0.7f,0.76f,0.86f);
 draw_logo_small(512,406,100);
}

int main(int argc,char**argv){
 const char*slash=strrchr(argv[0],'/');if(slash)snprintf(g_dir,sizeof g_dir,"%.*s",(int)(slash-argv[0]),argv[0]);
 const char*root=getenv("BOOST_ROOT");if(root)snprintf(g_root,sizeof g_root,"%s",root);
 snprintf(g_data_dir,sizeof g_data_dir,"%s",g_dir);
 if(argc>=3&&(!strcmp(argv[1],"--ram-daemon")||!strcmp(argv[1],"--perfil-daemon"))){
  snprintf(g_data_dir,sizeof g_data_dir,"%s",argv[2]);
  return !strcmp(argv[1],"--ram-daemon")?ram_daemon_main():perfil_daemon_main();
 }
 log_init(argv[0]);
 {char md[256];model(md,sizeof md);char m[400];snprintf(m,sizeof m,"modelo do aparelho: %s",md);logmsg(m);}
 reconcile_state();
 lang_load();
 ui_load();
 botoes_load();detect_device();
 int headless=0,frames=90;const char*shot=NULL;
 for(int i=1;i<argc;i++){
  if(!strcmp(argv[i],"--headless"))headless=1;
  else if(!strcmp(argv[i],"--frames")&&i+1<argc)frames=atoi(argv[++i]);
  else if(!strcmp(argv[i],"--screenshot")&&i+1<argc)shot=argv[++i];
  else if(!strcmp(argv[i],"--apply")&&i+1<argc){const char*a=argv[++i];int ok=0;snap_t before,after;g_action_detail[0]=0;g_action_changed=0;smart_reset();snapshot(&before);
    if(!strcmp(a,"cpu"))ok=do_cpu();else if(!strcmp(a,"gpu"))ok=do_gpu();else if(!strcmp(a,"mem"))ok=do_mem();
    else if(!strcmp(a,"cpumax"))ok=do_cpumax();
    else if(!strcmp(a,"toggle-cpumax"))ok=group_on("cpumax")?restore_cpumax():do_cpumax();
    else if(!strcmp(a,"toggle-cpu"))ok=group_on("cpu")?restore_group("cpu"):do_cpu();
    else if(!strcmp(a,"toggle-gpu"))ok=group_on("gpu")?restore_group("gpu"):do_gpu();
    else if(!strcmp(a,"toggle-mem"))ok=group_on("mem")?restore_group("mem"):do_mem();
    else if(!strcmp(a,"toggle-io"))ok=group_on("io")?restore_group("io"):do_io();
    else if(!strcmp(a,"jogo"))ok=do_jogo();
    else if(!strcmp(a,"toggle-jogo"))ok=group_on("jogo")?restore_group("jogo"):do_jogo();
    else if(!strcmp(a,"io"))ok=do_io();else if(!strcmp(a,"restore")||!strcmp(a,"desligar-booster"))ok=do_restore();
    else if(!strcmp(a,"gpumax"))ok=do_gpumax();
    else if(!strcmp(a,"toggle-gpumax"))ok=group_on("gpumax")?restore_gpumax():do_gpumax();
    else if(!strcmp(a,"gpulock"))ok=do_gpulock();
    else if(!strcmp(a,"toggle-gpulock"))ok=group_on("gpulock")?restore_group("gpulock"):do_gpulock();
    else if(!strcmp(a,"jogoextra"))ok=do_jogo_extra();
    else if(!strcmp(a,"toggle-jogoextra"))ok=group_on("jogoextra")?restore_group("jogoextra"):do_jogo_extra();
    else if(!strcmp(a,"rede"))ok=do_rede();
    else if(!strcmp(a,"toggle-rede"))ok=group_on("rede")?restore_group("rede"):do_rede();
    else if(!strcmp(a,"brilho"))ok=do_brilho();
    else if(!strcmp(a,"toggle-brilho"))ok=group_on("brilho")?restore_group("brilho"):do_brilho();
    else if(!strcmp(a,"limpar-cache"))ok=do_limpar_cache();
    else if(!strcmp(a,"zram-extra"))ok=do_zram_extra();
    else if(!strcmp(a,"toggle-zram-extra"))ok=group_on("zramextra")?restore_group("zramextra"):do_zram_extra();
    else if(!strcmp(a,"temperatura"))ok=do_temp_monitor();
    else if(!strcmp(a,"prioridade"))ok=do_prioridade();
    else if(!strcmp(a,"toggle-prioridade"))ok=group_on("prio")?restore_group("prio"):do_prioridade();
    else if(!strcmp(a,"ram-auto"))ok=do_ram_auto();
    else if(!strcmp(a,"perfil"))ok=do_perfil();
    else if(!strcmp(a,"toggle-ram-auto"))ok=group_on("ramauto")?restore_group("ramauto"):do_ram_auto();
    else if(!strcmp(a,"toggle-resposta"))ok=group_on("resposta")?restore_group("resposta"):do_resposta();
    else if(!strcmp(a,"toggle-cpu-sem-dormir"))ok=group_on("cpunodorme")?restore_group("cpunodorme"):do_cpu_nodorme();
    else if(!strcmp(a,"toggle-irq"))ok=group_on("irq")?restore_group("irq"):do_irq();
    else if(!strcmp(a,"toggle-perfil"))ok=group_on("perfil")?restore_group_perfil():do_perfil();
    else if(!strcmp(a,"animacao"))ok=do_animacao_toggle();
    else if(!strcmp(a,"novos-leve"))ok=novos_apply_level(0);
    else if(!strcmp(a,"novos-medio"))ok=novos_apply_level(1);
    else if(!strcmp(a,"novos-pesado"))ok=novos_apply_level(2);
    else if(!strcmp(a,"novos-diablo"))ok=novos_apply_level(3);
    else if(!strcmp(a,"modo-leve"))ok=do_preset(0);
    else if(!strcmp(a,"modo-medio"))ok=do_preset(1);
    else if(!strcmp(a,"modo-pesado"))ok=do_preset(2);
    else if(!strcmp(a,"modo-diablo"))ok=do_preset(3);
    else if(!strcmp(a,"toggle-extras"))ok=group_on("extras")?restore_group("extras"):do_extras();
    else if(!strcmp(a,"toggle-audiobuf"))ok=group_on("audiobuf")?restore_group("audiobuf"):do_audiobuf();
    else if(!strcmp(a,"fstrim"))ok=do_fstrim();
    else if(!strcmp(a,"teste-sd"))ok=do_teste_sd();
    else if(!strcmp(a,"detect")){char dl[700];detect_line(dl,sizeof dl);printf("detect aparelho=%s %s\n",detect_device()->model,dl);return 0;}
    else if(!strcmp(a,"thermal-test")){long long tc=bench_temp_c();int lim=bench_thermal_limit();printf("thermal-test temp=%lldC limite=%dC abortaria=%d\n",tc,lim,tc>=lim);return tc>=lim?0:1;}
    else if(!strcmp(a,"lock-test")){char why[300]="";g_danger_session=1;int allowed=lock_check(IT_CPUMAX,why,sizeof why);printf("lock-test allowed=%d why=%s\n",allowed,why);return allowed?1:0;}
    else if(!strcmp(a,"monitor"))ok=do_monitor_live();
    else if(!strcmp(a,"backup"))ok=do_backup_config(0);
    else if(!strcmp(a,"restaurar-backup"))ok=do_backup_config(1);
    else if(!strcmp(a,"sair-seguro")){safe_exit_cleanup("teste");printf("sair-seguro ok\n");return 0;}
    else if(!strcmp(a,"musica"))ok=do_music_toggle();
    else if(!strncmp(a,"volume-",7)){music_set_volume(atoi(a+7));snprintf(g_action_detail,sizeof g_action_detail,"Volume da musica %d%% salvo.",music_volume());g_action_changed=1;ok=1;}
    else if(!strcmp(a,"menu")){printf("menu itens=%d entradas=%d linhas=%d paginas=%d idioma=%s primeira=%d interface=%s interface_primeira=%d modo_ligado=%d\n",NITEMS,NMENU,MENU_ROWS,NPAGES,lang_code(g_lang),g_lang_first,ui_code(g_ui_mode),g_ui_first,mode_level_on());for(int row=0;row<MENU_ROWS;row++){int ar;int it=menu_row(row,&ar);if(it<0)printf("linha %d CABECALHO %s (nao selecionavel)\n",row,area_name(ar));else printf("linha %d item %d %s [%s]\n",row,it,item_name(it),area_name(ar));}return 0;}
    else if(!strcmp(a,"interface-status")){printf("interface=%s primeira=%d tela=%d modo_ligado=%d\n",ui_code(g_ui_mode),g_ui_first,g_ui_screen,mode_level_on());fflush(stdout);return 0;}
    else if(!strncmp(a,"interface-",10)){int m=ui_from_code(a+10);if(m<0)return 1;ok=ui_save(m);printf("interface=%s salvo=%d\n",ui_code(g_ui_mode),ok);fflush(stdout);return ok?0:1;}
    else if(!strncmp(a,"simples-modo-",13)){const char*n=a+13;int level=!strcmp(n,"leve")?0:!strcmp(n,"medio")?1:!strcmp(n,"pesado")?2:!strcmp(n,"diablo")?3:-1;if(level<0)return 1;simple_activate_mode(level);printf("simples modo=%s ligado=%d interface=%s\n",n,mode_level_on(),ui_code(g_ui_mode));return 0;}
    else if(!strncmp(a,"simples-teste-",14)){const char*n=a+14;int level=!strcmp(n,"leve")?0:!strcmp(n,"medio")?1:!strcmp(n,"pesado")?2:!strcmp(n,"diablo")?3:-1;if(level<0)return 1;printf("simples teste=%s item=%s\n",n,item_name(level==0?IT_FPSLEVE:level==1?IT_FPSMEDIO:level==2?IT_FPSPESADO:IT_FPSDIABLO));return 0;}
    else if(!strcmp(a,"simples-desligar")){ok=do_restore();printf("simples desligar ok=%d ligado=%d\n",ok,mode_level_on());return ok?0:1;}
    else if(!strcmp(a,"idioma-status")){printf("idioma=%s primeira=%d tela=%d\n",lang_code(g_lang),g_lang_first,g_lang_screen);fflush(stdout);return 0;}
    else if(!strncmp(a,"idioma-",7)){int l=lang_from_code(a+7);if(l<0)return 1;ok=lang_save(l);printf("idioma=%s salvo=%d\n",lang_code(g_lang),ok);fflush(stdout);return ok?0:1;}
    else if(!strcmp(a,"status")){char m[256];model(m,sizeof m);snap_t sn;snapshot(&sn);printf("modelo=%s boost=%d cpu=%s cpu_freq=%s cpu_disponiveis_khz=[%s] cpu_nota=%s memavail_mb=%ld zram=%s swap=%s io=%s temp=%s dirty=%s servicos=%s max_map_count=%s page_cluster=%s watermark=%s governor_check=%s\n",m,boost_on(),sn.cpu,sn.cpufreq,sn.cpu_avail_freq,sn.cpu_note,memavail_kb()/1024,sn.zram,sn.swapinfo,sn.io,sn.thermal,sn.dirty,sn.services,sn.maxmap,sn.pagecluster,sn.watermark,sn.gov_note);return 0;}
    snapshot(&after);write_report(a,&before,&after,ok);monitor_log("depois do apply");printf("apply %s ok=%d resultado=%s\n",a,ok,g_last_result);return ok?0:1;}
 }
 g_w=640;g_h=480;logmsg("abrindo janela/video...");video_init(g_w,g_h,headless);
 logmsg("janela aberta; resolvendo GLES2...");
 if(!gl_resolve()){logmsg("ERRO: GLES2 nao resolvido; fechando com codigo 1");return 1;}
 logmsg("GLES2 resolvido");
 g_prog=make_program();g_a_pos=p_glGetAttribLocation(g_prog,"pos");g_a_uv=p_glGetAttribLocation(g_prog,"uv");
 g_u_tex=p_glGetUniformLocation(g_prog,"tex");g_u_color=p_glGetUniformLocation(g_prog,"color");g_u_use_tex=p_glGetUniformLocation(g_prog,"use_tex");
 char logo[1200];snprintf(logo,sizeof logo,"%s/logo.png",g_dir);
 unsigned char*rgba=yuki_png_load_rgba(logo,&g_logo_w,&g_logo_h);
 if(rgba){p_glGenTextures(1,&g_logo_tex);p_glBindTexture(GL_TEXTURE_2D_,g_logo_tex);
  p_glTexParameteri(GL_TEXTURE_2D_,GL_TEXTURE_MIN_FILTER_,GL_LINEAR_);p_glTexParameteri(GL_TEXTURE_2D_,GL_TEXTURE_MAG_FILTER_,GL_LINEAR_);
  p_glTexParameteri(GL_TEXTURE_2D_,GL_TEXTURE_WRAP_S_,GL_CLAMP_TO_EDGE_);p_glTexParameteri(GL_TEXTURE_2D_,GL_TEXTURE_WRAP_T_,GL_CLAMP_TO_EDGE_);
  p_glTexImage2D(GL_TEXTURE_2D_,0,GL_RGBA_,g_logo_w,g_logo_h,0,GL_RGBA_,GL_UNSIGNED_BYTE_,rgba);free(rgba);}
 input_init();
 {char m[300];snprintf(m,sizeof m,"entradas evdev abertas=%d",ev_n);logmsg(m);}
 {const char*es=getenv("BOOST_SEL");if(es){g_sel=atoi(es);if(g_sel<0)g_sel=0;if(g_sel>=NITEMS)g_sel=NITEMS-1;g_page=area_of(g_sel);g_page_from=g_page;g_page_sel[g_page]=g_sel;}
  if(getenv("BOOST_EXPLAIN")){g_intro=0;g_explain=1;g_explain_scroll=atoi(getenv("BOOST_EXPLAIN_SCROLL")?getenv("BOOST_EXPLAIN_SCROLL"):"0");}}
 if(!headless&&music_on_pref())music_start();
 else if(headless)logmsg("[musica] headless: musica nao iniciada");
 else logmsg("[musica] desligada na preferencia salva");
 logmsg("menu aberto");
 if(headless&&!g_lang_screen&&!g_ui_screen)g_intro=0;
 for(int i=1;i<argc;i++)if(!strncmp(argv[i],"--bench",7)){int bm=!strcmp(argv[i],"--bench-medio")?1:!strcmp(argv[i],"--bench-pesado")?2:!strcmp(argv[i],"--bench-diablo")?3:0;run_bench_mode(bm);draw();if(shot)video_screenshot(shot);video_swap();safe_exit_cleanup("teste FPS");return 0;}
 for(int f=0;headless?f<frames:1;f++){
  if(g_calib_step){
   int code=input_poll_raw();
   if(code){
    char m[300];snprintf(m,sizeof m,"[botoes] calibracao passo=%d codigo bruto=%d",g_calib_step,code);logmsg(m);
    if(code==BTN_START){
     g_calib_step=0;
     {char m[300];snprintf(m,sizeof m,"[botoes] calibracao pulada com START; usando padrao do aparelho A=%d B=%d sem salvar",g_btn_a,g_btn_b);logmsg(m);}
    }else if(is_dpad_code(code)){
     logmsg("[botoes] D-pad ignorado na calibracao; aperte A ou B");
    }else if(g_calib_step==1){
     g_btn_a=code;g_calib_step=2;
    }else if(code==g_btn_a){
     logmsg("[botoes] mesmo botao do A; aperte o B, que e outro");
    }else{
     g_btn_b=code;g_calib_step=0;botoes_save();
     snprintf(g_msg,sizeof g_msg,"%s",T("BOTOES SALVOS","BUTTONS SAVED","BOTONES GUARDADOS","КНОПКИ СОХРАНЕНЫ"));
    }
   }
   if(video_poll_quit())break;
   draw();
   if(shot&&f==frames-1)video_screenshot(shot);
   video_swap();
   struct timespec ts={0,16000000};nanosleep(&ts,NULL);
   continue;
  }
  int ev=input_poll();
  if(ev){char m[400];snprintf(m,sizeof m,"botao ev=%d codigo=%d (A=%d B=%d) selecao_atual=%d (%s) explicacao=%d",ev,g_last_code,g_btn_a,g_btn_b,g_sel,g_items[g_sel].name,g_explain);logmsg(m);}
  if(g_lang_screen){
   if(ev==1||ev==5)g_lang_sel=(g_lang_sel+NLANG-1)%NLANG;
   else if(ev==2||ev==6)g_lang_sel=(g_lang_sel+1)%NLANG;
   else if(ev==3){lang_save(g_lang_sel);g_lang_screen=0;g_lang_first=0;}
   else if(ev==4&&!g_lang_first){g_lang_screen=0;g_lang_sel=g_lang;snprintf(g_msg,sizeof g_msg,"%s",T("CANCELADO","CANCELLED","CANCELADO","ОТМЕНЕНО"));}
  }
  else if(g_ui_screen){
   if(ev==1||ev==5)g_ui_sel=(g_ui_sel+1)%2;
   else if(ev==2||ev==6)g_ui_sel=(g_ui_sel+1)%2;
   else if(ev==3){ui_save(g_ui_sel);g_ui_screen=0;g_ui_first=0;}
   else if(ev==4&&!g_ui_first){g_ui_screen=0;g_ui_sel=g_ui_mode;snprintf(g_msg,sizeof g_msg,"%s",T("CANCELADO","CANCELLED","CANCELADO","ОТМЕНЕНО"));}
  }
  else if(g_intro){
   if(ev==3){g_intro=0;logmsg("[aviso] aviso inicial aceito com A; entrando no menu");snprintf(g_msg,sizeof g_msg,"%s",T("UM ITEM POR VEZ","ONE ITEM AT A TIME","UN ITEM POR VEZ","ПО ОДНОМУ ПУНКТУ"));}
   else if(ev==4){logmsg("[aviso] usuario saiu no aviso inicial com B");break;}
  }
  else if(g_volume_screen){
   if(ev==5||ev==6){
    music_set_volume(music_volume()+(ev==6?10:-10));
    snprintf(g_msg,sizeof g_msg,"%s: %d%%",item_name(IT_VOLUME),music_volume());
    if(music_on_pref()&&!g_music_dev)music_start();
   }else if(ev==3||ev==4){g_volume_screen=0;snprintf(g_msg,sizeof g_msg,"%s: %d%% %s",item_name(IT_VOLUME),music_volume(),T("SALVO","SAVED","GUARDADO","СОХРАНЕНО"));}
  }
  else if(g_explain){
   if(ev==1)g_explain_scroll--;
   else if(ev==2)g_explain_scroll++;
   else if(ev==3){g_explain=0;g_confirm_short=0;activate();if(g_quit)break;}
   else if(ev==4){g_explain=0;g_confirm_short=0;char m[300];snprintf(m,sizeof m,"[explicacao] usuario CANCELOU %s; nada alterado",g_items[g_sel].name);logmsg(m);snprintf(g_msg,sizeof g_msg,"%s",T("CANCELADO","CANCELLED","CANCELADO","ОТМЕНЕНО"));}
  }
  else if(g_ui_mode==UI_SIMPLES&&!g_status&&!g_bench){
   if(g_simple_confirm>=0){
    if(ev==3){int c=g_simple_confirm;g_simple_confirm=-1;if(c>=10){logmsg("[simples] teste FPS pesado/diablo confirmado com aviso");run_bench_mode(c-10);}else simple_activate_mode(c);}
    else if(ev==4){g_simple_confirm=-1;snprintf(g_msg,sizeof g_msg,"%s",T("CANCELADO","CANCELLED","CANCELADO","ОТМЕНЕНО"));}
   }
   else if(ev==1)g_simple_sel=(g_simple_sel+9)%10;
   else if(ev==2)g_simple_sel=(g_simple_sel+1)%10;
   else if(ev==3){simple_activate_sel();if(g_quit)break;}
   else if(ev==4)break;
  }
  else if(ev==1&&!g_status&&!g_bench)menu_move(-1);
  else if(ev==2&&!g_status&&!g_bench)menu_move(1);
  else if(ev==5&&!g_status&&!g_bench){page_move(-1);snprintf(g_msg,sizeof g_msg,"%s",area_name(g_page));}
  else if(ev==6&&!g_status&&!g_bench){page_move(1);snprintf(g_msg,sizeof g_msg,"%s",area_name(g_page));}
  else if(ev==3&&!g_status&&!g_bench){if(item_direct(g_sel)){char m[300];snprintf(m,sizeof m,"[config] %s direto, sem tela de explicacao",g_items[g_sel].name);logmsg(m);activate();}else open_explain();if(g_quit)break;}
  else if(ev==4){if(g_bench)g_bench=0;else if(g_status)g_status=0;else break;}
  if(video_poll_quit())break;
  if(f>0&&f%3600==0)monitor_log("menu aberto");
  draw();
  if(shot&&f==frames-1)video_screenshot(shot);
  video_swap();
  struct timespec ts={0,16000000};nanosleep(&ts,NULL);
 }
 logmsg("fechando pelo menu/B/SAIR; codigo 0");
 safe_exit_cleanup(g_quit?"SAIR":"B/menu");
 return 0;
}
