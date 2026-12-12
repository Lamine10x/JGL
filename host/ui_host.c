// Rend les ecrans du launcher en BMP pour les controler sur PC (depuis host/out) : ui_host.exe racine
#include "../source/ui.h"
#include <stdarg.h>
int scrW, scrH;
void plat_bip(int k) {}
void jlog(const char *f, ...) {}
s64 plat_ms(void) { return 1796850000000LL; }
static u32 buf[400 * 240];
static void out(const char *n, int w, void (*d)(Surf *)) {
  Surf s = {buf, w, 240, 0, 0, w, 240}; d(&s); FILE *f = fopen(n, "wb"); u8 b[54] = {'B', 'M'}; u32 x;
  x = 54; memcpy(b + 10, &x, 4); x = 40; memcpy(b + 14, &x, 4); x = w; memcpy(b + 18, &x, 4); x = -240; memcpy(b + 22, &x, 4); b[26] = 1; b[28] = 32;
  fwrite(b, 1, 54, f); fwrite(buf, 4, w * 240, f); fclose(f);
}
static void dp(Surf *s) { const char *b = getenv("BARRE"); if (b) bar_draw(s, *b == 49, 0, 0); else pad_draw(s, 53, 0); }
int main(int c, char **v) {
  strcpy(uiClock, "21:06"); uiBatt = 4; jgl_lang = c > 2; ui_scan(v[1]); for (int i = 0; i < 40; i++) ui_tick(1000 + i * 40);
  Game *g = ui_game(); if (g) { g->fav = 1; g->stars = 3; g->last = 1796763600; g->secs = 9900; ui_save(v[1], g); }
  if (c > 3) { for (int i = 0; i < 3; i++) ui_key(i ? K_DOWN : K_LEFT); int n = atoi(v[3]); while (n--) ui_key(K_A); ui_key(K_DOWN); ui_key(K_UP); ui_key(K_RIGHT); }
  { u16 *l = malloc(131072); FILE *f = fopen("../../romfs/banner.bin", "rb"), *o = fopen("home.565", "wb"); static u16 fr[96000]; if (l && f && o) { ui_home_lut(l); fseek(f, 4, 0); fread(fr, 2, 96000, f); for (int i = 0; i < 96000; i++) fr[i] = l[fr[i]]; fwrite(fr, 2, 96000, o); fclose(o); fclose(f); } }
  uiEye = -1; out("3d_r.bmp", 400, ui_draw_top); uiEye = 1; out("3d_l.bmp", 400, ui_draw_top); uiEye = 0;
  out("a_top.bmp", 400, ui_draw_top); out("b_bottom.bmp", 320, ui_draw_bottom); ui_key(K_L); for (int i = 0; i < 40; i++) ui_tick(9000 + i * 40); out("d_opt.bmp", 320, ui_draw_bottom); ui_key(K_B); out("c_load.bmp", 400, ui_draw_loading);
  out("e_pad.bmp", 320, dp); out("f_home.bmp", 320, ui_draw_home); ui_key(K_Y); for (int i = 0; i < 4; i++) ui_tick(19000 + i * 40); out("g_keys.bmp", 320, ui_draw_bottom); ui_key(K_B); ui_key(K_UP); for (int i = 0; i < 40; i++) ui_tick(29000 + i * 40); out("h_set.bmp", 320, ui_draw_bottom); ui_key(K_RIGHT);
  ui_err_begin(); ui_err_log("classe introuvable: javax/microedition/m3g/Graphics3D"); ui_err_log("EXCEPTION non geree: java/lang/NoClassDefFoundError: javax/microedition/m3g/Graphics3D (dans a.run)"); ui_err_end(0, 0, 9); out("i_err.bmp", 320, ui_draw_bottom); ui_key(K_B);
  ui_err_begin(); ui_err_log("EXCEPTION non geree: java/lang/NullPointerException: null (dans a.run)"); ui_err_end(0, 1, 9); out("j_err.bmp", 320, ui_draw_bottom); return 0;
}
