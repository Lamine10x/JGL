// JGL - VM Java (CLDC/MIDP) pour 3DS. Suppose des pointeurs 32 bits.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t u8; typedef int8_t s8; typedef uint16_t u16; typedef int16_t s16;
typedef uint32_t u32; typedef int32_t s32; typedef uint64_t u64; typedef int64_t s64;

// ---- zip / png (util.c)
typedef struct { char *name; u32 off, csize, usize; u16 method; } ZipEnt;
typedef struct { FILE *f; ZipEnt *e; int n; } Zip;
int  zip_open(Zip *z, const char *path);
void zip_close(Zip *z);
u8  *zip_read(Zip *z, const char *name, u32 *size);      // malloc, NULL si absent
int  inflate_raw(const u8 *in, u32 inlen, u8 *out, u32 outlen); // octets ecrits ou -1
int  png_size(const u8 *d, u32 len, int *w, int *h);
int  png_decode(const u8 *d, u32 len, u32 *out, int *alpha); // out = w*h ARGB
int  img_info(const u8 *d, u32 n, int *w, int *h); int img_decode(const u8 *d, u32 n, u32 *out, int w, int h, int *alpha); // JPEG (image.c)
void jlog(const char *fmt, ...);
char *manifest_get(const char *mf, const char *key);      // malloc

// ---- modele objet
typedef struct Class Class; typedef struct Method Method; typedef struct VThread VThread;
typedef struct Obj { Class *cls; u32 info; } Obj;            // info: bit0 marque GC, 16-31 moniteur
typedef struct Arr { Class *cls; u32 info; s32 len; } Arr;
#define SLOTS(o) ((u32*)((Obj*)(o)+1))
#define ADATA(a) ((void*)((Arr*)(a)+1))
typedef struct { Obj h; Arr *v; s32 off, cnt; } JString;
typedef struct { Obj h; JString *msg; } JThrowable;
typedef struct { Obj h; Class *k; } JClass;
typedef struct { Obj h; VThread *t; } JThread;
typedef struct { Obj h; Arr *px; s32 w,h_, tx,ty, x0,y0,x1,y1, color, font, half; } JGraphics;

enum { N_OK, N_RETRY, N_FRAME, N_REFRAME };
typedef int (*NativeFn)(u32 *a);
typedef struct { u16 start, end, handler, type; } ExEnt;
struct Method { const char *name, *desc; Class *cls; u8 *code; NativeFn native; ExEnt *ex;
  u16 flags, maxStack, maxLocals, nex, args, ret; s16 vt; u8 isClinit; };
typedef struct { const char *name, *desc; Class *cls; u16 flags; u32 *addr; u16 slot; u8 wide; } Field;
struct Class { const char *name; Class *super, *next; u16 flags, ncp; u8 *tag; u32 *cp;
  Class **ifs; Method *m; Field *f; Method **vt; u16 nifs, nm, nf, nvt, slots, nstat, nref; u16 *refs; u32 *statics;
  u8 state, isArr, esz; char et; VThread *initT; Class *elem, *arr; Obj *jc; };
enum { CS_LOADED, CS_INITING, CS_INITED };
typedef struct Frame { struct Frame *prev; Method *m; u8 *pc; u32 *sp, *loc; Obj *lock; } Frame;
enum { TS_RUN, TS_SLEEP, TS_BLOCK, TS_WAIT, TS_REACQ, TS_DEAD };
struct VThread { VThread *next; Obj *jo; u32 *stk, *end; Frame *f; int state; Obj *wobj; s64 wake; int saved; Obj *exc;
  s64 zArg, zFrom; int zSame, zPres, zMin, zMax; int ev, tPres, tCnt; }; // z : pauses regulieres (voir t_sleep)

extern VThread *cur; extern int budget, vm_quit; extern Zip zGame, zLib; extern Class *cString;
int   vm_start(const char *lib, const char *jar);    // 0 = ok
void  vm_run(void);
void  vm_free(void);
Class *class_load(const char *name);                 // NULL + exception
const char *intern(const char *s, int len);
Obj  *new_obj(Class *k);
Arr  *new_arr(const char *cls, int n);               // "[I", "[C"...
JString *new_str(const char *utf8);
extern int jgl_lang; // 0 francais, 1 anglais
#define T(fr, en) (jgl_lang ? (en) : (fr))
char *str_c(JString *s);                             // utf8, malloc
void  vm_throw(const char *cls, const char *msg);
int   is_sub(Class *a, Class *b);
Method *find_method(Class *k, const char *name, const char *desc);
Method *find_own(Class *k, const char *name, const char *desc);
int   push_frame(VThread *t, Method *m, u32 *loc);
int   start_init(VThread *t, Class *k);
Obj  *class_obj(Class *k);
VThread *thread_new(Obj *jo, Method *m, u32 arg0);
void  vm_gc(void); u32 heap_free(void); u32 heap_total(void); extern u32 gc_since;
int   mon_enter(VThread *t, Obj *o); int mon_exit(VThread *t, Obj *o);
int   mon_wait(Obj *o, s64 ms); int mon_notify(Obj *o, int all);
void  vm_kick(void);
extern int vm_speed; s64 vm_ms(void);               // vitesse du jeu en % et horloge correspondante
NativeFn native_find(const char *cls, const char *name);

// ---- dessin (gfx.c)
typedef struct { u32 *px; int w, h, x0, y0, x1, y1; } Surf;
extern int scr_half; // grands ecrans (480x800...) dessines un point sur deux : c'est deja plus que ce que montre la console
void g_blit_half(Surf *s, const u32 *src, int stride, int w, int h, int tr, int dx, int dy, int alpha);
void g_blit_src2(Surf *s, const u32 *src, int sw, int sx, int sy, int w, int h, int tr, int dx, int dy, int half);
void g_text_half(Surf *s, const u16 *t, int n, int x, int y, int f, u32 c);
void g_fill(Surf *s, int x, int y, int w, int h, u32 c);
void g_line(Surf *s, int x0, int y0, int x1, int y1, u32 c);
void g_arc(Surf *s, int x, int y, int w, int h, int st, int ext, u32 c, int fill);
void g_round(Surf *s, int x, int y, int w, int h, int r, u32 c);
void g_rr(Surf *s, int x, int y, int w, int h, int r, u32 c);
void g_tri(Surf *s, int x0,int y0,int x1,int y1,int x2,int y2, u32 c);
void g_blit(Surf *s, const u32 *src, int stride, int w, int h, int tr, int dx, int dy, int alpha);
int  g_text(Surf *s, const u16 *t, int n, int x, int y, int font, u32 c); // y = haut, renvoie largeur
int  g_textw(const u16 *t, int n, int font);
int  g_fonth(int font); int g_fontbase(int font);
int  g_utf8(Surf *s, const char *t, int x, int y, int font, u32 c, int maxw);
int  g_utf8w(const char *t, int font);

// ---- plateforme
typedef struct { int type, a, b; } Ev;               // 1 touche 2 relache 3 repete 4 ptr+ 5 glisse 6 ptr-
void ev_push(int type, int a, int b); int ev_pop(Ev *e); void ev_clear(void);
extern const s16 scr_sizes[][2]; extern const int NSIZE; extern int scr_guess;   // tailles d'ecran connues ; celle que le jeu semble attendre, ou -1
void scr_hint(int w, int h); void scr_draw(int x, int y, int w, int h); void scr_reset(void);
extern int scrW, scrH; extern char saveDir[256]; extern char jarPath[256];
s64  plat_ms(void); void plat_sleep(int ms); void plat_poll(void);
void plat_present(const u32 *px, int w, int h);
int  plat_input(const char *title, const char *init, int max, int flags, char *out, int outsz);
