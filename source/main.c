// Point d'entree 3DS : ecrans, boutons, tactile, clavier systeme, journal
#include <3ds.h>
#include <stdarg.h>
#include <sys/stat.h>
#include "ui.h"
#include "audio.h"
#include "music.h"

u32 __stacksize__ = 256 * 1024;             // le GC balaye la pile C
u32 __ctru_linear_heap_size = 4 << 20;      // peu de memoire lineaire : le reste pour Java
#define ROOT "sdmc:/jgl"
int scrW, scrH; char saveDir[256], jarPath[256];
static int appExit, mode, stylus, askQuit, autoSize, resized; static s64 askT, quitT;

// ---------- journal : sdmc:/jgl/log.txt
static FILE *logf_; static int logn;
void jlog(const char *fmt, ...) {
  char b[400]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
  ui_err_log(b);
  if (logf_ && logn++ < 3000) { fprintf(logf_, "%s\n", b); fflush(logf_); }
}
s64 plat_ms(void) { return (s64)osGetTime() - 2208988800000LL; }
void plat_sleep(int ms) { svcSleepThread((s64)ms * 1000000); }

// ---------- affichage (framebuffer 3DS : colonnes de 240 pixels, de bas en haut)
static inline u16 c565(u32 p) { return ((p >> 8) & 0xf800) | ((p >> 5) & 0x7e0) | ((p >> 3) & 0x1f); }
static u16 *fb_get(gfxScreen_t s) { return (u16*)gfxGetFramebuffer(s, GFX_LEFT, NULL, NULL); }
static void fb_show(gfxScreen_t s) { u16 w, h; u8 *p = gfxGetFramebuffer(s, GFX_LEFT, &w, &h); GSPGPU_FlushDataCache(p, w * h * 2); gfxScreenSwapBuffers(s, false); }
static void blit_scaled(u16 *fb, const u32 *px, int w, int h, int ox, int oy, int dw, int dh, int smooth) {
  if (dw == w && dh == h) {
    for (int x = 0; x < w; x++) { u16 *d = fb + (ox + x) * 240 + 239 - oy; const u32 *s = px + x; for (int y = h; y--; s += w) *d-- = c565(*s); }
    return;
  }
  u32 stx = (w << 16) / dw, sty = (h << 16) / dh;
  for (int y0 = 0; y0 < dh; y0 += 40) { int nb = dh - y0 < 40 ? dh - y0 : 40; // par bandes : le cache de la console est petit
  for (int x = 0; x < dw; x++) {
    u16 *d = fb + (ox + x) * 240 + 239 - oy - y0; u32 fx = x * stx + (smooth ? 0 : stx / 2), xi = fx >> 16, wx = (fx >> 12) & 15; int nx = xi + 1 < (u32)w ? 1 : 0;
    const u32 *col = px + xi; u32 fy = y0 * sty + (smooth ? 0 : sty / 2);
    if (!smooth) { for (int y = nb; y--; fy += sty) *d-- = c565(col[(fy >> 16) * w]); continue; }
    for (int y = nb; y--; fy += sty) {
      u32 yi = fy >> 16, wy = (fy >> 12) & 15; const u32 *a = col + yi * w, *b = yi + 1 < (u32)h ? a + w : a;
      u32 p0 = a[0], p1 = a[nx], p2 = b[0], p3 = b[nx];
      if (p0 == p1 && p0 == p2 && p0 == p3) { *d-- = c565(p0); continue; }
      u32 w3 = wx * wy, w1 = wx * 16 - w3, w2 = wy * 16 - w3, w0 = 256 - w1 - w2 - w3;
      u32 rb = (p0 & 0xff00ff) * w0 + (p1 & 0xff00ff) * w1 + (p2 & 0xff00ff) * w2 + (p3 & 0xff00ff) * w3;
      u32 g = ((p0 >> 8) & 255) * w0 + ((p1 >> 8) & 255) * w1 + ((p2 >> 8) & 255) * w2 + ((p3 >> 8) & 255) * w3;
      *d-- = (rb >> 16 & 0xf800) | (g >> 5 & 0x7e0) | (rb >> 11 & 0x1f);
    }
  } }
}
// image couchee : lignes du jeu -> colonnes de l'ecran (W = hauteur physique 240, H = largeur)
static void fit(int w, int h, int W, int H, int *dw, int *dh);
static void blit_turn(u16 *fb, const u32 *px, int w, int h, int W, int H, int *ox, int *oy, int *dw, int *dh, int smooth) {
  fit(w, h, W, H, dw, dh); *ox = (W - *dw) / 2; *oy = (H - *dh) / 2; u32 sx = (w << 16) / *dw, sy = (h << 16) / *dh; smooth = smooth && sx > 0x10000;
  for (int y = 0; y < *dh; y++) {
    u16 *d = fb + (*oy + y) * 240 + *ox; u32 yi = y * sy >> 16, fx = 0; const u32 *a = px + yi * w, *b = yi + 1 < (u32)h && smooth ? a + w : a;
    if (smooth) for (int x = 0; x < *dw; x++, fx += sx) { u32 i = fx >> 16, j = i + 1 < (u32)w ? i + 1 : i, p0 = a[i], p1 = a[j], p2 = b[i], p3 = b[j]; u32 rb = (p0 & 0xff00ff) + (p1 & 0xff00ff) + (p2 & 0xff00ff) + (p3 & 0xff00ff), g = (p0 & 0xff00) + (p1 & 0xff00) + (p2 & 0xff00) + (p3 & 0xff00); *d++ = (rb >> 10 & 0xf800) | (g >> 7 & 0x7e0) | (rb >> 5 & 0x1f); } // moyenne de 4 pixels
    else for (int x = 0; x < *dw; x++, fx += sx) *d++ = c565(a[fx >> 16]);
  }
}
static void fit(int w, int h, int W, int H, int *dw, int *dh) {
  *dw = w; *dh = h; if (w > W || h > H) { if (w * H > h * W) { *dw = W; *dh = h * W / w; } else { *dh = H; *dw = w * H / h; } }
}
static const u32 *game; static int gw, gh, pending, topClear; static s64 lastShow;
#define TURNED (mode == MODE_ROTATE || mode == MODE_TURN)
static Game *pg; static u32 presN; // jeu en cours, images montrees
static u32 *uibuf; static int padKey, botClear, botPend; static s64 lastBot;
static int bx, by, bw, bh; // zone du jeu sur l'ecran du bas en mode stylet
static void show_bottom(void) { // mode stylet : le jeu et sa barre de commandes
  u16 *b = fb_get(GFX_BOTTOM); botPend = 0; lastBot = plat_ms();
  if (botClear > 0) { Surf s = {uibuf, 320, 240, 0, 0, 320, 240}; bar_draw(&s, !TURNED, padKey, askQuit); blit_scaled(b, uibuf, 320, 240, 0, 0, 320, 240, 0); botClear--; }
  if (game && TURNED) { blit_turn(b + BAR_H, game, gw, gh, 240 - BAR_H, 320, &bx, &by, &bw, &bh, 1); bx += BAR_H; }
  else if (game) { fit(gw, gh, 320 - BAR_W, 240, &bw, &bh); bx = (320 - BAR_W - bw) / 2; by = (240 - bh) / 2; blit_scaled(b, game, gw, gh, bx, by, bw, bh, 0); }
  fb_show(GFX_BOTTOM);
}
// compteur d'images par seconde (bouton START)
static int fpsOn, fpsN, fpsV; static s64 fpsT;
static void draw_fps(u16 *fb) {
  static u32 px[40 * 14]; Surf s = {px, 40, 14, 0, 0, 40, 14}; char b[12]; snprintf(b, sizeof b, "%d FPS", fpsV); g_fill(&s, 0, 0, 40, 14, 0xff000000); g_utf8(&s, b, 2, 1, 0, 0xffffe060, 0); blit_scaled(fb, px, 40, 14, 0, 0, 40, 14, 0);
}
static void show_game(void) {
  pending = 0; lastShow = plat_ms(); if (!game) return;
  u16 *fb = fb_get(GFX_TOP); int dw, dh; if (topClear > 0) { memset(fb, 0, 400 * 240 * 2); topClear--; }
  if (TURNED) { // console tenue tournee d'un quart de tour : l'ecran devient 240x400
    int ox, oy; blit_turn(fb, game, gw, gh, 240, 400, &ox, &oy, &dw, &dh, 1);
  } else {
    if (mode == MODE_STRETCH) dw = 400, dh = 240; else fit(gw, gh, 400, 240, &dw, &dh);
    blit_scaled(fb, game, gw, gh, (400 - dw) / 2, (240 - dh) / 2, dw, dh, mode != MODE_SHARP);
  }
  if (fpsOn) draw_fps(fb);
  fb_show(GFX_TOP);
  if (stylus) { if (botClear > 0 || lastShow - lastBot >= 50) show_bottom(); else botPend = 1; } // ecran du bas rafraichi moins souvent : plus fluide
}
void plat_present(const u32 *px, int w, int h) { if (w != gw || h != gh) botClear = topClear = 2; game = px; gw = w; gh = h; pending = 1; fpsN++; presN++; if (plat_ms() - lastShow >= 15) show_game(); }
static void show_ui(gfxScreen_t sc, void (*draw)(Surf *)) {
  int w = sc == GFX_TOP ? 400 : 320; Surf s = {uibuf, w, 240, 0, 0, w, 240};
  draw(&s); blit_scaled(fb_get(sc), uibuf, w, 240, 0, 0, w, 240, 0); fb_show(sc);
}
// ecran du haut du launcher, avec relief selon le curseur 3D
static int is3D;
static void set_3d(int on) { if (on != is3D) { is3D = on; gfxSet3D(on); } }
static void show_top(void) {
  float sl = osGet3DSliderState(); if (sl < .02f) { set_3d(0); show_ui(GFX_TOP, ui_draw_top); return; }
  set_3d(1); Surf s = {uibuf, 400, 240, 0, 0, 400, 240};
  for (int e = 0; e < 2; e++) { uiEye = e ? -sl : sl; ui_draw_top(&s); u16 *fb = (u16*)gfxGetFramebuffer(GFX_TOP, e ? GFX_RIGHT : GFX_LEFT, NULL, NULL); blit_scaled(fb, uibuf, 400, 240, 0, 0, 400, 240, 0); GSPGPU_FlushDataCache(fb, 400 * 240 * 2); }
  uiEye = 0; gfxScreenSwapBuffers(GFX_TOP, true);
}
static void draw_pad(Surf *s) { pad_draw(s, padKey, askQuit); }

// ---------- entrees en jeu
static void redraw_pad(void) { if (stylus) { botClear = 2; show_bottom(); botPend = 1; } else show_ui(GFX_BOTTOM, draw_pad); }
static void redraw_all(void) { topClear = 2; pending = 1; redraw_pad(); }
static void ask_exit(void) { ev_push(8, 0, 0); if (!quitT) quitT = plat_ms(); }
static const u32 kdir[4] = {KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_LEFT}, kbtn[6] = {KEY_A, KEY_B, KEY_X, KEY_Y, KEY_L, KEY_R};
static int repKey; static s64 repT; static int selUsed;
// Un appui tres court est garde jusqu'a l'image suivante (150 ms au plus) : un jeu lent ne le rate plus.
enum { S_DIAG = 10, S_PAD, NSLOT }; static struct { int code, up; u32 n; s64 t; } slot[NSLOT]; // 0-3 croix, 4-9 boutons, diagonale, clavier tactile
static int gx(void) { return gw << scr_half; } static int gy(void) { return gh << scr_half; } // taille vue par le jeu
static void send_up(int i) { int c = slot[i].code; if (!c) return; if (c == ACT_TOUCH) ev_push(6, gx() / 2, gy() / 2); else ev_push(2, c, 0); if (repKey == c) repKey = 0; slot[i].code = slot[i].up = 0; }
static void key_down(int i, int c, s64 now) {
  if (slot[i].code) send_up(i); if (!c) return; slot[i].code = c; slot[i].up = 0; slot[i].n = presN; slot[i].t = now;
  if (c == ACT_TOUCH) { ev_push(4, gx() / 2, gy() / 2); return; } ev_push(1, c, 0); repKey = c; repT = now + 400;
}
static void key_up(int i) { if (slot[i].code) { slot[i].up = 1; if (repKey == slot[i].code) repKey = 0; } }
void plat_poll(void) {
  s64 now = plat_ms();
  if (!aptMainLoop()) { appExit = 1; ask_exit(); }
  if (autoSize && scr_guess >= 0 && !quitT) { resized = 1; ask_exit(); } // le jeu attend une autre taille d'ecran : on le relance
  if (quitT && now - quitT > 2000) vm_quit = 1; // le jeu ne repond plus
  hidScanInput(); u32 down = hidKeysDown(), up = hidKeysUp(), held = hidKeysHeld();
  static const s8 dcode[4] = {-1, -4, -2, -3}, diag[16] = {0, 0, 0, 51, 0, 0, 57, 0, 0, 49, 0, 0, 55}; // masque haut 1, droite 2, bas 4, gauche 8
  int dm = 0; for (int i = 0; i < 4; i++) if (held & kdir[i]) dm |= 1 << (mode == MODE_ROTATE ? (i + 1) & 3 : i);
  int dg = pg && pg->diag ? diag[dm] : 0; if (dg) dm = 0;
  for (int i = 0; i < 5; i++) { // croix et stick : seuls les changements sont envoyes
    int s = i < 4 ? i : S_DIAG, c = i < 4 ? dm >> i & 1 ? dcode[i] : 0 : dg, old = slot[s].up ? 0 : slot[s].code;
    if (c != old) { if (c) key_down(s, c, now); else if (dg) send_up(s); else key_up(s); } }
  for (int i = 0; i < 6; i++) { if ((down & kbtn[i]) && pg) key_down(4 + i, pg->key[i], now); if (up & kbtn[i]) key_up(4 + i); }
  for (int i = 0; i < NSLOT; i++) if (slot[i].up && (presN - slot[i].n >= 2 || now - slot[i].t >= 150)) send_up(i);
  if ((held & KEY_START) && (held & KEY_SELECT)) { selUsed = 1; ask_exit(); }
  if ((up & KEY_START) && !(held & KEY_SELECT) && !selUsed) { fpsOn = !fpsOn; topClear = 2; pending = 1; }
  if (now - fpsT >= 1000) { fpsV = now - fpsT < 3000 ? (int)((fpsN * 1000 + 500) / (now - fpsT)) : 0; fpsN = 0; fpsT = now; }
  if (down & (KEY_SELECT | KEY_START)) selUsed = selUsed && (held & ~down & (KEY_SELECT | KEY_START));
  if ((up & KEY_SELECT) && !selUsed) { stylus = !stylus; redraw_all(); }
  if (askQuit && now - askT > 3000) { askQuit = 0; redraw_pad(); }
  static touchPosition tp; static int lastX, lastY, onBar, tUp; static u32 tN; static s64 tT; if (held & KEY_TOUCH) hidTouchRead(&tp);
  if (tUp && (presN - tN >= 2 || now - tT >= 150)) { tUp = 0; ev_push(6, lastX, lastY); }
  if (down & KEY_TOUCH) onBar = !stylus || bar_hit(!TURNED, tp.px, tp.py);
  if (!onBar) {
    if (stylus && game && bw > 0) {
      int x = TURNED ? (239 - tp.py - bx) * gx() / bw : (tp.px - bx) * gx() / bw, y = TURNED ? (tp.px - by) * gy() / bh : (tp.py - by) * gy() / bh; x = x < 0 ? 0 : x >= gx() ? gx() - 1 : x; y = y < 0 ? 0 : y >= gy() ? gy() - 1 : y;
      if (down & KEY_TOUCH) { if (tUp) ev_push(6, lastX, lastY); tUp = 0; tN = presN; tT = now; ev_push(4, x, y); lastX = x; lastY = y; }
      else if ((held & KEY_TOUCH) && (x != lastX || y != lastY)) { ev_push(5, x, y); lastX = x; lastY = y; }
      else if (up & KEY_TOUCH) tUp = 1;
    }
  } else if (down & KEY_TOUCH) {
    int k = stylus ? bar_hit(!TURNED, tp.px, tp.py) : pad_hit(tp.px, tp.py), wasAsk = askQuit; askQuit = 0;
    if (k == PAD_MODE) { mode = (mode + 1) % NMODE; topClear = 2; pending = 1; }
    else if (k == PAD_STYLUS || k == PAD_KEYS) { stylus = k == PAD_STYLUS; pending = 1; padKey = 0; k = 0; }
    else if (k == PAD_QUIT) { if (wasAsk) ask_exit(); else { askQuit = 1; askT = now; } }
    else if (k) key_down(S_PAD, k, now);
    padKey = k; redraw_pad();
  }
  if ((up & KEY_TOUCH) && padKey) { key_up(S_PAD); padKey = 0; redraw_pad(); }
  if (repKey && now >= repT) { ev_push(3, repKey, 0); repT = now + 100; }
  if (pending && now - lastShow >= 15) show_game();
  if (stylus && botPend && now - lastBot >= 50) show_bottom();
}
static int keyboard(const char *title, const char *init, int max, int flags, int allowEmpty, char *out, int n) {
  SwkbdState k; swkbdInit(&k, (flags & 0xffff) == 2 || (flags & 0xffff) == 3 ? SWKBD_TYPE_NUMPAD : SWKBD_TYPE_NORMAL, 2, max < 1 ? 1 : max > 300 ? 300 : max);
  if (allowEmpty) swkbdSetValidation(&k, SWKBD_ANYTHING, 0, 0);
  swkbdSetInitialText(&k, init); swkbdSetHintText(&k, title); if (flags & 0x10000) swkbdSetPasswordMode(&k, SWKBD_PASSWORD_HIDE_DELAY);
  out[0] = 0; return swkbdInputText(&k, out, n) == SWKBD_BUTTON_RIGHT;
}
int plat_input(const char *title, const char *init, int max, int flags, char *out, int n) { int ok = keyboard(title, init, max, flags, 0, out, n); redraw_all(); repKey = 0; return ok; }
// ---------- sortie audio : un fil mixe en continu (audio.c) ; sans fichier dspfirm.cdc, il tourne a vide
#define ABUF 512
static ndspWaveBuf wbuf[3]; static s16 *abuf; static LightEvent aev; static volatile int aRun; static Thread aTh;
static void audio_cb(void *p) { (void)p; LightEvent_Signal(&aev); }
static void audio_main(void *p) {
  int dsp = p != NULL, n = 0; static s16 mute[ABUF];
  while (aRun) {
    if (!dsp) { svcSleepThread(ABUF * 1000000000LL / SND_RATE); snd_mix(mute, ABUF); continue; }
    while (wbuf[n].status == NDSP_WBUF_FREE || wbuf[n].status == NDSP_WBUF_DONE) { snd_mix((s16*)wbuf[n].data_vaddr, ABUF); DSP_FlushDataCache(wbuf[n].data_vaddr, ABUF * 2); ndspChnWaveBufAdd(0, &wbuf[n]); n = (n + 1) % 3; }
    LightEvent_Wait(&aev);
  }
}
static void audio_start(void) {
  int ok = R_SUCCEEDED(ndspInit()); uiNoDsp = !ok; LightEvent_Init(&aev, RESET_ONESHOT);
  if (ok && (abuf = linearAlloc(ABUF * 2 * 3))) {
    ndspSetOutputMode(NDSP_OUTPUT_STEREO); ndspChnReset(0); ndspChnSetInterp(0, NDSP_INTERP_LINEAR); ndspChnSetRate(0, SND_RATE); ndspChnSetFormat(0, NDSP_FORMAT_MONO_PCM16); float m[12] = {.9f, .9f}; ndspChnSetMix(0, m);
    for (int i = 0; i < 3; i++) { wbuf[i].data_vaddr = abuf + i * ABUF; wbuf[i].nsamples = ABUF; } ndspSetCallback(audio_cb, NULL);
  }
  s32 pr = 0x30; svcGetThreadPriority(&pr, CUR_THREAD_HANDLE); aRun = 1; aTh = threadCreate(audio_main, abuf, 16 * 1024, pr - 1, -2, false);
}
static void audio_stop(void) { aRun = 0; LightEvent_Signal(&aev); if (aTh) { threadJoin(aTh, 1000000000); threadFree(aTh); } if (!uiNoDsp) ndspExit(); }
void plat_bip(int k) { // petits sons du menu
  if (k == BIP_PLAY) { static const s8 t[] = {-2, 1, -3, 30, -8, 45, 72, 2, 76, 2, 79, 2, 84, 5}; int id = snd_new((const u8*)t, sizeof t, 1); if (id) snd_play(id, 1); return; }
  if (k == BIP_MOVE) snd_tone(79, 18, 22); else if (k == BIP_OK) { snd_tone(84, 45, 32); snd_tone(88, 45, 22); } else snd_tone(67, 45, 32);
}
// musique du menu
static int musId, musMood;
static void music_stop(void) { if (musId) { snd_stop(musId); snd_free(musId); musId = 0; } }
static void music_tick(void) {
  if (musId && (!uiMusic || musMood != ui_mood() || snd_playing(musId) < 0)) music_stop(); if (!uiMusic || musId || uiNoDsp) return;
  static u8 b[MUS_MAX]; musMood = ui_mood(); musId = snd_new(b, music_make(b, musMood), 0); if (musId) { snd_vol(musId, 45); snd_play(musId, -1); }
}
static void play(Game *g) {
  music_stop(); set_3d(0);
  again: show_ui(GFX_TOP, ui_draw_loading);
  g->last = plat_ms() / 1000; ui_save(ROOT, g); ui_save_dir(ROOT, g, saveDir, sizeof saveDir); snprintf(jarPath, sizeof jarPath, ROOT "/games/%.230s", g->file);
  scrW = g->w; scrH = g->h; mode = g->mode; autoSize = !g->det; resized = 0; stylus = scrW >= 360 && scrH >= 360; askQuit = padKey = repKey = 0; quitT = 0; vm_quit = 0; game = NULL; pending = 0; topClear = 2; ui_err_begin(); snd_enabled = uiSound; vm_speed = uiSpeed[g->speed]; memset(slot, 0, sizeof slot); pg = g; keys_default(g); scr_half = g->w >= 480 && g->h >= 480 && !g->net; ev_clear();
  redraw_pad();
  logf_ = fopen(ROOT "/log.txt", "w"); logn = 0; jlog("Jeu : %s (%dx%d)", g->file, scrW, scrH); s64 t0 = plat_ms();
  int r = vm_start("romfs:/classes.jar", jarPath); if (!r) vm_run();
  if (resized && scr_guess >= 0 && !appExit) { g->w = scr_sizes[scr_guess][0]; g->h = scr_sizes[scr_guess][1]; g->det = 1; if (g->w >= 360) g->mode = mode = MODE_TURN; }
  if (game) ui_save_shot(ROOT, g, game, gw, gh);
  game = NULL; vm_free(); if (logf_) { fclose(logf_); logf_ = NULL; }
  s64 d = (plat_ms() - t0) / 1000; if (!resized) ui_err_end(r, quitT != 0, (int)d); if (d > 0 && d < 86400) g->secs += (u32)d;
  g->mode = mode; ui_save(ROOT, g); if (resized && !appExit) goto again; snd_enabled = 1; ui_refresh();
}
// ---------- ecran d'accueil anime (romfs:/banner.bin, fait par tools/make_assets.py)
static void home(void) {
  FILE *f = fopen("romfs:/banner.bin", "rb"); if (!f) return;
  set_3d(0); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); u8 *b = malloc(n); u16 *fr = malloc(192000), *lut = ui_theme() ? malloc(131072) : NULL; if (lut) ui_home_lut(lut);
  if (b && fr && fread(b, 1, n, f) == (size_t)n && n > 192004) {
    const u8 *first = b + 4 + 192000, *p = first; u32 nf = *(u32*)b, k = 0; memcpy(fr, b + 4, 192000); if (lut) for (int i = 0; i < 96000; i++) fr[i] = lut[fr[i]]; show_ui(GFX_BOTTOM, ui_draw_home);
    while (aptMainLoop()) {
      hidScanInput(); if (hidKeysDown() & (KEY_A | KEY_START | KEY_TOUCH)) break;
      s64 t = plat_ms(); memcpy(fb_get(GFX_TOP), fr, 192000); fb_show(GFX_TOP);
      u32 len; memcpy(&len, p, 4); const u16 *o = (const u16*)(p + 4), *e = o + len; u32 pos = 0;
      while (o + 1 < e) { u32 skip = o[0], cnt = o[1]; o += 2; pos += skip; if (pos + cnt > 96000 || o + cnt > e) break; if (lut) for (u32 i = 0; i < cnt; i++) fr[pos + i] = lut[o[i]]; else memcpy(fr + pos, o, cnt * 2); pos += cnt; o += cnt; }
      p += 4 + len * 2; if (++k >= nf) { k = 0; p = first; }
      while (plat_ms() - t < 83) gspWaitForVBlank();
    }
  }
  free(b); free(fr); free(lut); fclose(f);
}
static u32 statusT; static int status(void) { // heure et batterie : 1 si l'affichage doit changer
  u32 m = (u32)(plat_ms() / 60000); if (m == statusT) return 0; statusT = m;
  snprintf(uiClock, sizeof uiClock, "%02u:%02u", (unsigned)(m / 60 % 24), (unsigned)(m % 60)); u8 l; if (R_SUCCEEDED(PTMU_GetBatteryLevel(&l))) uiBatt = l > 5 ? 5 : l; return 1;
}
int main(void) {
  gfxInit(GSP_RGB565_OES, GSP_RGB565_OES, false); gfxSetDoubleBuffering(GFX_TOP, true); gfxSetDoubleBuffering(GFX_BOTTOM, true); romfsInit(); ptmuInit(); osSetSpeedupEnable(true);
  uibuf = malloc(400 * 240 * 4); hidSetRepeatParameters(20, 5); { u8 l = CFG_LANGUAGE_FR; cfguInit(); if (R_SUCCEEDED(CFGU_GetSystemLanguage(&l))) jgl_lang = l != CFG_LANGUAGE_FR; cfguExit(); } // langue de la console par defaut
  ui_scan(ROOT); audio_start(); music_tick(); home(); hidScanInput(); status(); int redraw = 1;
  static const struct { u32 k; int u; } km[] = {{KEY_LEFT,K_LEFT},{KEY_RIGHT,K_RIGHT},{KEY_A,K_A},{KEY_B,K_B},{KEY_X,K_X},{KEY_Y,K_Y},{KEY_L,K_L},{KEY_START,K_START}};
  while (!appExit && aptMainLoop()) {
    music_tick(); static float osl; float sl = osGet3DSliderState(); if (sl != osl) { osl = sl; redraw = 1; }
    int dr = ui_tick(plat_ms()); if (status() || redraw) dr = 3; redraw = 0; if (dr & 1) show_top(); if (dr & 2) show_ui(GFX_BOTTOM, ui_draw_bottom);
    gspWaitForVBlank(); hidScanInput(); u32 down = hidKeysDown(), rep = hidKeysDownRepeat(); int r = UI_NONE;
    if (rep & KEY_UP) r = ui_key(K_UP); else if (rep & KEY_DOWN) r = ui_key(K_DOWN); else if (uiCovers && (rep & (KEY_LEFT | KEY_RIGHT))) r = ui_key(rep & KEY_LEFT ? K_LEFT : K_RIGHT);
    else if (down & KEY_TOUCH) { touchPosition t; hidTouchRead(&t); r = ui_touch(t.px, t.py); }
    else for (size_t i = 0; i < sizeof km / sizeof *km; i++) if (down & km[i].k) { r = ui_key(km[i].u); break; }
    if (r) redraw = 1;
    if (r == UI_QUIT) break;
    if (r == UI_HOME) home();
    if (r == UI_RESCAN) ui_scan(ROOT);
    if (r == UI_SEARCH) { char q[40]; if (keyboard(T("Rechercher un jeu", "Search for a game"), uiSearch, 30, 0, 1, q, sizeof q)) { strcpy(uiSearch, q); ui_refresh(); } }
    if (r == UI_PLAY) play(ui_game());
  }
  audio_stop(); ptmuExit(); romfsExit(); gfxExit(); return 0;
}
