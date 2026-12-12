#include "ui.h"
#include <math.h>
#ifdef _WIN32
#include <io.h>
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <dirent.h>
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0777)
#endif
#define BAR th(0xff1b2f47)
#define PANEL th(0xff15253a)
#define LINE th(0xff2d4864)
#define CYAN accent()
#define LOL (uiTheme == 6) // Lollipop : theme clair
#define CYB (uiTheme == 7) // Cyberpunk
#define NOI (uiTheme == 8) // Noir
#define BLA (uiTheme == 9) // Blanc
#define BW (uiTheme == 10) // noir et blanc pur
#define CLAIR (LOL || BLA)
#define TXT (LOL ? 0xff5a1440 : CYB ? 0xff3df5b5 : NOI ? 0xffe6e6e6 : BLA ? 0xff1a1a1a : BW ? 0xffffffff : 0xfff4f8fc)
#define DIM th(0xff9db2c8)
#define GOLD (CLAIR ? 0xffffa800 : CYB ? 0xffff5fd2 : BW ? 0xffffffff : 0xffffc83a)
#define WARN (CLAIR ? 0xffc04000 : 0xffffa050)
#define QUIT(ask) ((ask) ? BW ? 0xff606060 : CLAIR ? 0xffff8a9a : 0xffb03038 : BW ? 0xff000000 : CLAIR ? 0xffffd6da : 0xff3c1c26)
#define INK (CLAIR ? 0xffffffff : NOI || BW ? 0xff000000 : CYB ? 0xff0a0c12 : 0xff06202a)
static int uiTheme, uiSort; int uiSound = 1, uiNoDsp, uiCovers = 1, uiBips = 1, uiAnim = 1, uiMusic = 1; float uiEye;
#define D3(n) ((int)(uiEye * (n) + (uiEye < 0 ? -.5f : .5f))) // decalage d'un objet : positif = il sort de l'ecran
// animations : valeurs affichees qui rejoignent en douceur la vraie valeur
static float aSel, aScr, aTab, aSet, aSetScr, aPan, aP, aCov; const s16 uiSpeed[NSPEED] = {50, 75, 100, 125, 150, 200};
#define NTHEME 11
#define NSORT 4
static const s16 themeHue[NTHEME] = {0, 85, 165, 200, -60, 112, 1, 1, 1, 1, 1};
static u32 th(u32 c) { // couleur du theme bleu -> theme choisi (rotation de teinte)
  static const u32 pal[][6] = { // couleur de base, Lollipop, Cyberpunk, Noir, Blanc, B&W
    {0x070d18,0xfff0f7,0x05060c,0x000000,0xf0f0f0,0x000000},{0x102238,0xffffff,0x0d1017,0x0a0a0a,0xffffff,0x000000},{0x0b1524,0xfff0f7,0x05070d,0x000000,0xf2f2f2,0x000000},{0x0f1c2e,0xffffff,0x080b12,0x101010,0xffffff,0x000000},{0x101f33,0xfff5fa,0x0a0d14,0x0c0c0c,0xfafafa,0x000000},{0x144a60,0xffc2e0,0x0a3a38,0x333333,0xdcdcdc,0x4a4a4a},{0x15253a,0xffffff,0x0e131b,0x161616,0xffffff,0x000000},
    {0x16273d,0xff9fcf,0x0a0d14,0x000000,0xe0e0e0,0x000000},{0x1b2f47,0xffe1f0,0x0b0f16,0x0e0e0e,0xececec,0x000000},{0x1b3048,0xffe1f0,0x101820,0x1c1c1c,0xececec,0x000000},{0x1c2f47,0xffe1f0,0x0e131b,0x141414,0xececec,0x000000},{0x1c3048,0xffd0e6,0x123028,0x222222,0xdedede,0x404040},{0x22395a,0xffc4e2,0x10151e,0x1a1a1a,0xf6f6f6,0x000000},{0x2d4864,0xff9fcf,0x0f6a58,0x303030,0xbdbdbd,0xffffff},
    {0x3a4f68,0xf3c4dc,0x244a48,0x404040,0xd0d0d0,0x505050},{0x5f7892,0xc06a98,0x1c8a6c,0x707070,0x808080,0xa0a0a0},{0x9db2c8,0xa8447c,0x1fb088,0x9a9a9a,0x606060,0xc8c8c8},{0xc8e8f0,0x7a1c52,0x8dffd8,0xd0d0d0,0x303030,0xffffff},{0x2fd0e6,0xe6267f,0xf2f23a,0xc8c8c8,0x202020,0xffffff}};
  if (uiTheme >= 6) { for (size_t i = 0; i < sizeof pal / sizeof *pal; i++) if (pal[i][0] == (c & 0xffffff)) return (c & 0xff000000) | pal[i][uiTheme - 5]; return c; }
  int d = themeHue[uiTheme]; if (!d) return c;
  int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255, mx = r > g ? r : g, mn = r < g ? r : g; if (b > mx) mx = b; if (b < mn) mn = b; int k = mx - mn; if (!k) return c;
  float h = mx == r ? (float)(g - b) / k : mx == g ? 2 + (float)(b - r) / k : 4 + (float)(r - g) / k; h += d / 60.0f; while (h < 0) h += 6; while (h >= 6) h -= 6;
  int i = (int)h, up = mn + (int)(k * (h - i)), dn = mx - (int)(k * (h - i)); static const u8 o[6][3] = {{0,1,3},{2,0,3},{3,0,1},{3,2,0},{1,3,0},{0,3,2}}; int v[4] = {mx, up, dn, mn};
  if (d == 112) for (int j = 0; j < 4; j++) { v[j] = v[j] * 3 / 2; if (v[j] > 255) v[j] = 255; } // rose : un peu plus clair
  return (c & 0xff000000) | (u32)v[o[i][0]] << 16 | (u32)v[o[i][1]] << 8 | (u32)v[o[i][2]];
}
static u32 accent(void) { if (uiTheme == 5) return 0xffff86c8; u32 c = th(0xff2fd0e6), o = c & 0xff000000; int k = uiTheme == 1 ? 45 : uiTheme == 2 ? 25 : 0; for (int i = 0; i < 24; i += 8) { u32 v = c >> i & 255; o |= (v + (255 - v) * k / 100) << i; } return o; } // eclairci si trop sombre
Game *games; int ngames; char uiMsg[200], uiSearch[40], uiClock[8]; int uiBatt = 5;
static const char *modeName[2][NMODE] = {{"Adapté, lissé", "Adapté, net", "Plein écran", "Console tournée", "Image tournée"}, {"Fit, smooth", "Fit, sharp", "Full screen", "Rotated console", "Rotated image"}};
#define sizes scr_sizes
static char rootDir[128]; static int *view, nview, sel, scroll, tab, panel, psel, setSel; // panel : 1 options, 2 touches, 3 erreur
enum { T_ALL, T_FAV, T_RECENT, T_SET }; enum { P_NONE, P_OPT, P_KEYS, P_ERR };

// ---------- donnees
static void load_cfg(Game *g) {
  char p[420]; ui_save_dir(rootDir, g, p, 380); strcat(p, "/config.txt"); FILE *f = fopen(p, "r"); if (!f) return;
  int w = 0, h = 0, m = 0, fav = 0, st = 0, sec = 0, sp = 2, det = 0, net = 0, kd = 0, dg = 0, k[6] = {0}; long long last = 0; int n = fscanf(f, "%d %d %d %d %d %d %lld %d %d %d %d %d %d %d %d %d %d %d", &w, &h, &m, &fav, &st, &sec, &last, &sp, &det, &net, &kd, &dg, k, k + 1, k + 2, k + 3, k + 4, k + 5); fclose(f);
  if (n >= 3 && w >= 64 && w <= 900 && h >= 64 && h <= 900 && m >= 0 && m < NMODE) { g->w = w; g->h = h; g->mode = m; }
  if (n >= 7) { g->fav = fav == 1; g->stars = st >= 0 && st <= 5 ? st : 0; g->secs = sec > 0 ? sec : 0; g->last = last; }
  g->det = n >= 9 ? det == 1 : n >= 3 && (w != 240 || h != 320); // 1 : taille choisie ou deja detectee
  if (n >= 10) g->net = net == 1; if (n == 18 && kd == 1) { g->keyed = 1; g->diag = dg == 1; for (int i = 0; i < 6; i++) g->key[i] = (s16)k[i]; }
  if (n >= 8 && sp >= 0 && sp < NSPEED) g->speed = sp;
}
static void add(const char *fn) {
  size_t n = strlen(fn); if (n < 5 || n > 250 || fn[0] == '.' || fn[n - 4] != '.' || (fn[n - 3] | 32) != 'j' || (fn[n - 2] | 32) != 'a' || (fn[n - 1] | 32) != 'r') return;
  Game *ng = realloc(games, (ngames + 1) * sizeof(Game)); if (!ng) return;
  games = ng; Game *g = &games[ngames++]; memset(g, 0, sizeof *g); strcpy(g->file, fn); snprintf(g->name, sizeof g->name, "%.*s", (int)(n - 4 > 90 ? 90 : n - 4), fn); g->w = 240; g->h = 320; g->speed = 2;
}
static int low(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int cmp(const void *a, const void *b) {
  const u8 *x = (const u8*)((const Game*)a)->file, *y = (const u8*)((const Game*)b)->file;
  for (; *x && *y; x++, y++) { int p = low(*x), q = low(*y); if (p != q) return p - q; } return *x - *y;
}
static int cmp_last(const void *a, const void *b) { s64 x = games[*(const int*)a].last, y = games[*(const int*)b].last; return x < y ? 1 : x > y ? -1 : 0; }
static int cmp_sort(const void *a, const void *b) { int i = *(const int*)a, j = *(const int*)b, d = 0; Game *x = &games[i], *y = &games[j]; if (uiSort == 1) d = y->stars - x->stars; else if (uiSort == 2) d = x->secs < y->secs ? 1 : x->secs > y->secs ? -1 : 0; else if (uiSort == 3) d = y->fav - x->fav; return d ? d : i - j; }
static int has(const char *s, const char *q) { for (; *s; s++) { int i = 0; while (q[i] && low((u8)s[i]) == low((u8)q[i])) i++; if (!q[i]) return 1; } return !*q; }
// ---------- touches : ce que fait chaque bouton de la console
static const s16 acts[] = {-5, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 42, 35, -6, -7, -1, -2, -3, -4, ACT_TOUCH, 0};
#define NACT ((int)(sizeof acts / sizeof *acts))
static const char *actName[2][NACT] = {{"OK", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "#", "Menu gauche", "Menu droite", "Haut", "Bas", "Gauche", "Droite", "Toucher l'écran", "Rien"}, {"OK", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "#", "Left menu", "Right menu", "Up", "Down", "Left", "Right", "Tap the screen", "Nothing"}};
static int act_of(int k) { for (int i = 0; i < NACT; i++) if (acts[i] == k) return i; return 0; }
void keys_default(Game *g) {
  static const struct { const char *n; s16 k[6]; u8 diag; } prof[] = {{"Assassin's Creed", {-5, 48, 51, 49, -6, -7}, 1}, {"High School Hook", {-5, 48, 42, 35, -6, -7}, 1}}; // A B X Y L R
  static const s16 std[6] = {-5, 48, 42, 35, -6, -7}; if (g->keyed) return;
  memcpy(g->key, std, sizeof std); g->diag = 0; if (g->w >= 480 && g->h >= 480) g->key[1] = ACT_TOUCH;
  for (size_t i = 0; i < sizeof prof / sizeof *prof; i++) if (has(g->name, prof[i].n)) { memcpy(g->key, prof[i].k, sizeof std); g->diag = prof[i].diag; }
}
void ui_save_dir(const char *root, Game *g, char *out, int n) { snprintf(out, n, "%s/saves/%.*s", root, (int)strlen(g->file) - 4, g->file); }
void ui_save(const char *root, Game *g) {
  char p[400]; ui_save_dir(root, g, p, 380); MKDIR(p); strcat(p, "/config.txt"); FILE *f = fopen(p, "w"); if (!f) return;
  fprintf(f, "%d %d %d %d %d %d %lld %d %d %d %d %d %d %d %d %d %d %d\n", g->w, g->h, g->mode, g->fav, g->stars, (int)g->secs, (long long)g->last, g->speed, g->det, g->net, g->keyed, g->diag, g->key[0], g->key[1], g->key[2], g->key[3], g->key[4], g->key[5]); fclose(f);
}
static void load_info(Game *g) {
  if (g->loaded) return; g->loaded = 1;
  char p[420]; Zip z; u32 n; snprintf(p, 420, "%s/games/%s", rootDir, g->file);
  if (zip_open(&z, p)) { snprintf(g->vendor, sizeof g->vendor, "%s", T("Fichier illisible", "Unreadable file")); return; }
  fseek(z.f, 0, SEEK_END); g->size = (u32)ftell(z.f);
  char *mf = (char*)zip_read(&z, "META-INF/MANIFEST.MF", &n), *s;
  if (mf) {
    if ((s = manifest_get(mf, "MIDlet-Name"))) { if (*s) snprintf(g->name, sizeof g->name, "%s", s); free(s); }
    if ((s = manifest_get(mf, "MIDlet-Vendor"))) { snprintf(g->vendor, sizeof g->vendor, "%s", s); free(s); }
    if ((s = manifest_get(mf, "MIDlet-Version"))) { snprintf(g->version, sizeof g->version, "%s", s); free(s); }
    if ((s = manifest_get(mf, "MicroEdition-Icon")) || (s = manifest_get(mf, "MIDlet-Icon"))) { snprintf(g->icon, sizeof g->icon, "%s", s); free(s); }
    if (!g->icon[0] && (s = manifest_get(mf, "MIDlet-1"))) {
      char *a = strchr(s, ','), *b = a ? strchr(a + 1, ',') : NULL;
      if (b) { a++; while (*a == ' ') a++; while (b > a && b[-1] == ' ') b--; snprintf(g->icon, sizeof g->icon, "%.*s", (int)(b - a), a); } free(s); }
    free(mf);
  } else snprintf(g->vendor, sizeof g->vendor, "%s", T("Pas un jeu J2ME", "Not a J2ME game"));
  const char *ic = g->icon; if (*ic == '/') ic++;
  u8 *d = *ic ? zip_read(&z, ic, &n) : NULL; int w, h, al;
  if (d && !png_size(d, n, &w, &h) && w <= 128 && h <= 128) { g->ipx = malloc(w * h * 4); if (g->ipx && png_decode(d, n, g->ipx, &al)) { free(g->ipx); g->ipx = NULL; } g->iw = w; g->ih = h; }
  free(d); zip_close(&z);
}
#define NROW 6
static void fix_scroll(void) { if (sel < scroll) scroll = sel; if (sel >= scroll + NROW) scroll = sel - NROW + 1; }
static void cov_reset(void);
static void build(void) {
  int keep = nview && sel < nview && view ? view[sel] : -1; nview = 0; free(view); view = malloc((ngames + 1) * sizeof(int));
  for (int i = 0; view && i < ngames; i++) {
    Game *g = &games[i]; if ((tab == T_FAV && !g->fav) || (tab == T_RECENT && !g->last)) continue;
    if (uiSearch[0]) { load_info(g); if (!has(g->name, uiSearch) && !has(g->vendor, uiSearch)) continue; }
    view[nview++] = i; }
  if (tab == T_RECENT && nview) qsort(view, nview, sizeof(int), cmp_last); else if (uiSort && nview) qsort(view, nview, sizeof(int), cmp_sort);
  sel = 0; scroll = 0; for (int i = 0; i < nview; i++) if (view[i] == keep) sel = i;
  fix_scroll(); aSel = aCov = (float)sel; aScr = (float)scroll;
}
void ui_refresh(void) { build(); }
static void save_lang(void) { char p[160]; snprintf(p, 160, "%s/lang.txt", rootDir); FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%s %d %d %d %d %d %d %d\n", T("fr", "en"), uiTheme, uiSort, uiSound, uiCovers, uiBips, uiAnim, uiMusic); fclose(f); } }
void ui_scan(const char *root) {
  char p[300]; if (root != rootDir) snprintf(rootDir, sizeof rootDir, "%s", root);
  snprintf(p, 300, "%s/lang.txt", root); FILE *lf = fopen(p, "r"); if (lf) { char b[4] = ""; int t = 0, o = 0, q = 1, v = 1, w = 1, a = 1, mu = 1; fscanf(lf, "%3s %d %d %d %d %d %d %d", b, &t, &o, &q, &v, &w, &a, &mu); fclose(lf); uiMusic = mu != 0; uiCovers = v != 0; uiBips = w != 0; uiAnim = a != 0; uiTheme = t >= 0 && t < NTHEME ? t : 0; uiSort = o >= 0 && o < NSORT ? o : 0; uiSound = q != 0; if (!strncmp(b, "fr", 2)) jgl_lang = 0; else if (!strncmp(b, "en", 2)) jgl_lang = 1; }
  MKDIR(root); snprintf(p, 300, "%s/games", root); MKDIR(p); snprintf(p, 300, "%s/saves", root); MKDIR(p);
  for (int i = 0; i < ngames; i++) free(games[i].ipx);
  cov_reset(); free(games); games = NULL; ngames = nview = sel = 0; snprintf(p, 300, "%s/games", root);
#ifdef _WIN32
  struct _finddata_t fd; strcat(p, "/*.jar"); intptr_t h = _findfirst(p, &fd); if (h != -1) { do add(fd.name); while (!_findnext(h, &fd)); _findclose(h); }
#else
  DIR *d = opendir(p); struct dirent *e; if (d) { while ((e = readdir(d))) add(e->d_name); closedir(d); }
#endif
  if (ngames) qsort(games, ngames, sizeof(Game), cmp);
  for (int i = 0; i < ngames; i++) load_cfg(&games[i]);
  build();
}
Game *ui_game(void) { return tab != T_SET && nview ? &games[view[sel]] : NULL; }

// ---------- captures d'ecran des jeux
// jaquettes gardees en memoire
#define NCOV 9
static struct { int gi, ok; u32 use; u32 *px; } cov[NCOV]; static u32 covUse;
static void cov_reset(void) { for (int i = 0; i < NCOV; i++) cov[i].gi = -1; }
static u32 *get_cover(int gi) { // NULL : pas encore de capture
  int b = 0; for (int i = 0; i < NCOV; i++) { if (cov[i].px && cov[i].gi == gi) { cov[i].use = ++covUse; return cov[i].ok ? cov[i].px : NULL; } if (cov[i].use < cov[b].use) b = i; }
  if (!cov[b].px && !(cov[b].px = malloc(SHOT_W * SHOT_H * 4))) return NULL;
  cov[b].gi = gi; cov[b].use = ++covUse; cov[b].ok = 0; char p[400]; ui_save_dir(rootDir, &games[gi], p, 380); strcat(p, "/shot.565"); FILE *f = fopen(p, "rb"); if (!f) return NULL;
  static u16 o[SHOT_W * SHOT_H]; cov[b].ok = fread(o, 1, sizeof o, f) == sizeof o; fclose(f); if (!cov[b].ok) return NULL;
  for (int i = 0; i < SHOT_W * SHOT_H; i++) { u32 v = o[i]; cov[b].px[i] = 0xff000000 | (v >> 11) * 255 / 31 << 16 | (v >> 5 & 63) * 255 / 63 << 8 | (v & 31) * 255 / 31; }
  return cov[b].px;
}
static u32 shot[SHOT_W * SHOT_H]; static int shotOk; static char shotFile[256];
void ui_save_shot(const char *root, Game *g, const u32 *px, int w, int h) {
  static u16 o[SHOT_W * SHOT_H]; memset(o, 0, sizeof o); if (!px || w < 1 || h < 1) return;
  int dw = SHOT_W, dh = h * SHOT_W / w; if (dh > SHOT_H) { dh = SHOT_H; dw = w * SHOT_H / h; } int ox = (SHOT_W - dw) / 2, oy = (SHOT_H - dh) / 2;
  for (int y = 0; y < dh; y++) for (int x = 0; x < dw; x++) { // moyenne de la zone source
    int xa = x * w / dw, xb = (x + 1) * w / dw, ya = y * h / dh, yb = (y + 1) * h / dh; if (xb <= xa) xb = xa + 1; if (yb <= ya) yb = ya + 1; u32 r = 0, gr = 0, b = 0, n = 0;
    for (int j = ya; j < yb; j++) for (int i = xa; i < xb; i++) { u32 v = px[j * w + i]; r += v >> 16 & 255; gr += v >> 8 & 255; b += v & 255; n++; }
    o[(oy + y) * SHOT_W + ox + x] = (u16)((r / n >> 3) << 11 | (gr / n >> 2) << 5 | b / n >> 3); }
  char p[400]; ui_save_dir(root, g, p, 380); strcat(p, "/shot.565"); FILE *f = fopen(p, "wb"); if (f) { fwrite(o, 1, sizeof o, f); fclose(f); } shotFile[0] = 0; cov_reset();
}
static int get_shot(Game *g) {
  if (!strcmp(shotFile, g->file)) return shotOk;
  strcpy(shotFile, g->file); shotOk = 0; char p[400]; ui_save_dir(rootDir, g, p, 380); strcat(p, "/shot.565"); FILE *f = fopen(p, "rb"); if (!f) return 0;
  static u16 o[SHOT_W * SHOT_H]; shotOk = fread(o, 1, sizeof o, f) == sizeof o; fclose(f);
  for (int i = 0; i < SHOT_W * SHOT_H; i++) { u32 v = o[i]; shot[i] = 0xff000000 | (v >> 11) * 255 / 31 << 16 | (v >> 5 & 63) * 255 / 63 << 8 | (v & 31) * 255 / 31; }
  return shotOk;
}

// ---------- dessin commun
static u32 mix(u32 a, u32 b, int k, int n) { u32 r = 0xff000000; for (int s = 0; s < 24; s += 8) { int x = a >> s & 255, y = b >> s & 255; r |= (u32)(x + (y - x) * k / n) << s; } return r; }
#include "ui_fond.h"
static void bg(Surf *s) { u32 a = th(0xff102238), b = th(0xff070d18); for (int y = 0; y < s->h; y++) g_fill(s, 0, y, s->w, 1, mix(a, b, y, s->h)); if (s->w == 400 && uiAnim) fond_draw(s); }
int ui_theme(void) { return uiTheme; }
int ui_mood(void) { return uiTheme == 1 || uiTheme == 2 || CYB || NOI || BW; }
// accueil : le decor bleu prend la couleur du theme, le logo et la tasse gardent la leur
void ui_home_lut(u16 *lut) {
  static const u32 duo[5][2] = {{0xc83a86, 0xffe4f2}, {0x05060c, 0x00e6a0}, {0x000000, 0xc8c8c8}, {0x7f8894, 0xffffff}, {0, 0xffffff}};
  for (int i = 0; i < 65536; i++) {
    int r = (i >> 11) * 255 / 31, g = (i >> 5 & 63) * 255 / 63, b = (i & 31) * 255 / 31, mx = r > g ? r : g; if (b > mx) mx = b; u32 o = (u32)(r << 16 | g << 8 | b), n;
    int k = ((b - r) * 100 / (mx + 8) - 12) * 4; if (BW) k = 100; if (CLAIR && (120 - mx) * 2 > k) k = (120 - mx) * 2; if (k > 100) k = 100; if (k <= 0 || !uiTheme) { lut[i] = (u16)i; continue; }
    if (uiTheme >= 6) n = mix(duo[uiTheme - 6][0], duo[uiTheme - 6][1], BW ? (r * 3 + g * 6 + b) / 10 : mx, 255); else n = th(0xff000000 | o);
    n = mix(o, n, k, 100); lut[i] = (u16)((n >> 8 & 0xf800) | (n >> 5 & 0x7e0) | (n >> 3 & 31)); }
}
static void box(Surf *s, int x, int y, int w, int h, int r, u32 border, u32 fill) { g_rr(s, x, y, w, h, r, border); g_rr(s, x + 1, y + 1, w - 2, h - 2, r - 1, fill); }
static void glow(Surf *s, int x, int y, int w, int h, int r) { g_rr(s, x - 2, y - 2, w + 4, h + 4, r + 2, th(0x302fd0e6)); g_rr(s, x - 1, y - 1, w + 2, h + 2, r + 1, th(0x502fd0e6)); box(s, x, y, w, h, r, CYAN, th(0xff144a60)); }
static void center(Surf *s, const char *t, int x, int w, int y, int f, u32 c) { int tw = g_utf8w(t, f); if (tw > w) tw = w; g_utf8(s, t, x + (w - tw) / 2, y, f, c, w); }
static void right(Surf *s, const char *t, int x, int y, int f, u32 c) { g_utf8(s, t, x - g_utf8w(t, f), y, f, c, 0); }
static void icon(Surf *s, Game *g, int x, int y, int b) {
  if (!g->ipx) { static const u32 pal[] = {0xff2f6f9f, 0xff8a5a2b, 0xff3f7f5a, 0xff7a4a8a, 0xff9a4040}; u32 h = 0; for (const char *p = g->file; *p; p++) h = h * 31 + (u8)*p;
    char t[2] = {g->name[0] > 0 ? g->name[0] : '?', 0}; int f = b > 24 ? 4 : 3; g_rr(s, x, y, b, b, b / 5, pal[h % 5]); g_utf8(s, t, x + (b - g_utf8w(t, f)) / 2, y + (b - g_fonth(f)) / 2, f, TXT, 0); return; }
  int m = g->iw > g->ih ? g->iw : g->ih;
  for (int j = 0; j < b; j++) for (int i = 0; i < b; i++) { int sx = i * m / b - (m - g->iw) / 2, sy = j * m / b - (m - g->ih) / 2;
    if (sx >= 0 && sy >= 0 && sx < g->iw && sy < g->ih) g_fill(s, x + i, y + j, 1, 1, g->ipx[sy * g->iw + sx]); }
}
static void star(Surf *s, int cx, int cy, u32 c) { static const s8 p[] = {0,-6, 2,-2, 6,-2, 3,1, 4,5, 0,3, -4,5, -3,1, -6,-2, -2,-2}; for (int i = 0; i < 10; i++) { int j = (i + 1) % 10; g_tri(s, cx, cy, cx + p[i*2], cy + p[i*2+1], cx + p[j*2], cy + p[j*2+1], c); } }
static void fmt_size(char *b, int n, u32 z) { if (z >= 1000000) snprintf(b, n, T("%d.%d Mo", "%d.%d MB"), (int)(z / 1000000), (int)(z / 100000 % 10)); else snprintf(b, n, T("%d Ko", "%d KB"), (int)((z + 999) / 1000)); }
// bouton 3DS rond (A, X, Y) suivi d'un texte
static void hint(Surf *s, int x, int y, int w, int h, const char *k, const char *t, int main) {
  if (main) g_rr(s, x, y, w, h, 5, CYAN); else box(s, x, y, w, h, 5, LINE, th(0xff1b3048));
  int f = main ? 3 : 0, tw = 15 + 4 + g_utf8w(t, f), px = x + (w - tw) / 2, cy = y + (h - 15) / 2; u32 fg = main ? INK : TXT;
  g_rr(s, px, cy, 15, 15, 7, fg); center(s, k, px, 15, cy + 1, 0, main ? CYAN : th(0xff1b3048)); g_utf8(s, t, px + 19, y + (h - g_fonth(f)) / 2, f, fg, 0);
}
static void header(Surf *s) {
  static u32 logo[400]; static int lg; // logo 20x20 du romfs
#ifdef __3DS__
  const char *lp = "romfs:/logo.png";
#else
  const char *lp = "../../romfs/logo.png";
#endif
  if (!lg) { lg = -1; FILE *f = fopen(lp, "rb"); if (f) { static u8 d[4096]; u32 n = (u32)fread(d, 1, sizeof d, f); int w, h, al; fclose(f); if (!png_size(d, n, &w, &h) && w == 20 && h == 20 && !png_decode(d, n, logo, &al)) lg = 1; } }
  u32 h0 = th(0xff22395a), h1 = th(0xff16273d); for (int y = 0; y < 26; y++) g_fill(s, 0, y, 400, 1, mix(h0, h1, y, 26)); g_fill(s, 0, 26, 400, 1, LINE);
  if (lg > 0) g_blit(s, logo, 20, 20, 20, 0, 8, 3, 1);
  int x = 34; x += g_utf8(s, "JGL " JGL_VERSION, x, 6, 3, TXT, 0); g_utf8(s, "  Java Game Launcher", x, 6, 1, DIM, 0);
  right(s, uiClock, 392, 6, 3, TXT); int bx = 392 - 44 - 24;
  g_rr(s, bx, 8, 22, 11, 3, TXT); g_rr(s, bx + 1, 9, 20, 9, 2, th(0xff1b2f47)); g_fill(s, bx + 22, 11, 2, 5, TXT); g_fill(s, bx + 3, 11, 16 * uiBatt / 5, 5, uiBatt > 1 ? TXT : 0xffff5050);
}
static int field(Surf *s, int x, int lim, int y, const char *k, const char *v) { x += g_utf8(s, k, x, y, 0, DIM, 0); x += g_utf8(s, " ", x, y, 0, DIM, 0); g_utf8(s, v, x, y, 0, TXT, lim - x); return y + 18; }
static int title(Surf *s, const char *t, int x, int y, int w) { // une ou deux lignes
  if (g_utf8w(t, 4) <= w) { g_utf8(s, t, x, y, 4, TXT, 0); return y + 24; }
  char a[96]; int cut = 0; for (int i = 0; t[i] && i < 90; i++) if (t[i] == ' ') { snprintf(a, i + 1 < 96 ? i + 1 : 96, "%s", t); if (g_utf8w(a, 4) > w) break; cut = i; }
  if (!cut) { g_utf8(s, t, x, y, 4, TXT, w); return y + 24; }
  snprintf(a, cut + 1, "%s", t); g_utf8(s, a, x, y, 4, TXT, w); g_utf8(s, t + cut + 1, x, y + 19, 4, TXT, w); return y + 43;
}
static int fiche(Surf *s, Game *g, int x, int lim, int y) { // renseignements du jeu
  char b[96];
  y = field(s, x, lim, y, T("Éditeur :", "Publisher:"), g->vendor[0] ? g->vendor : T("Inconnu", "Unknown")); y = field(s, x, lim, y, T("Version :", "Version:"), g->version[0] ? g->version : T("Inconnue", "Unknown"));
  snprintf(b, 96, "%d×%d (%s)", g->w, g->h, g->w < g->h ? "portrait" : g->w == g->h ? T("carré", "square") : T("paysage", "landscape")); y = field(s, x, lim, y, T("Résolution :", "Resolution:"), b);
  y = field(s, x, lim, y, T("Affichage :", "Display:"), modeName[jgl_lang][g->mode]); fmt_size(b, 96, g->size); y = field(s, x, lim, y, T("Taille :", "Size:"), b);
  if (g->last) { int d = (int)(plat_ms() / 86400000 - g->last / 86400); if (d <= 0) strcpy(b, T("Aujourd'hui", "Today")); else if (d == 1) strcpy(b, T("Hier", "Yesterday")); else snprintf(b, 96, T("Il y a %d jours", "%d days ago"), d); } else strcpy(b, T("Jamais", "Never"));
  y = field(s, x, lim, y, T("Dernière partie :", "Last played:"), b);
  snprintf(b, 96, "%02dh %02dm", (int)(g->secs / 3600), (int)(g->secs / 60 % 60)); field(s, x, lim, y, T("Temps de jeu :", "Play time:"), b); return y;
}
// ---------- jaquettes qui defilent
static float cov_d(int i) { float d = i - aCov; if (nview >= 5) { while (d > nview / 2.f) d -= nview; while (d < -nview / 2.f) d += nview; } return d; }
static void cover(Surf *s, int gi, int cx, int cy, int h, int front) {
  Game *g = &games[gi]; int w = h * SHOT_W / SHOT_H, x = cx - w / 2, y = cy - h / 2; u32 *px = get_cover(gi);
  if (front) { g_rr(s, x - 5, y - 5, w + 10, h + 10, 8, th(0x302fd0e6)); g_rr(s, x - 3, y - 3, w + 6, h + 6, 6, CYAN); } else g_rr(s, x - 2, y - 2, w + 4, h + 4, 5, LINE);
  if (!px) { load_info(g); g_fill(s, x, y, w, h, th(0xff0b1524)); int b = w * 6 / 10; if (x > -w && x < 400) icon(s, g, cx - b / 2, cy - b / 2, b); return; }
  int x0 = x < 0 ? 0 : x, x1 = x + w > s->w ? s->w : x + w; u32 st = (SHOT_W << 16) / w;
  for (int j = 0; j < h; j++) { const u32 *q = px + j * SHOT_H / h * SHOT_W; u32 *d = s->px + (y + j) * s->w, f = (x0 - x) * st; for (int k = x0; k < x1; k++, f += st) { u32 v = q[f >> 16]; d[k] = front ? v : 0xff000000 | (v - ((v >> 2) & 0x3f3f3f)); } }
}
static void draw_covers(Surf *s, Game *g) {
  int id[8], n = 0; float ds[8];
  for (int i = 0; i < nview; i++) { float d = cov_d(i), e = fabsf(d); if (e >= 2.6f || n >= 8) continue; int k = n++; while (k && fabsf(ds[k - 1]) < e) { ds[k] = ds[k - 1]; id[k] = id[k - 1]; k--; } ds[k] = d; id[k] = i; } // les plus loin d'abord
  for (int k = 0; k < n; k++) { float e = fabsf(ds[k]), o = e < 1 ? e * 108 : 108 + (e - 1) * 70; cover(s, view[id[k]], 200 + (int)(ds[k] < 0 ? -o : o) + D3(e < 1 ? 6 - 8 * e : -2 - 2 * (e - 1)), 108, (int)(e < 1 ? 138 - 40 * e : 98 - 18 * (e - 1)), e < .5f); }
  load_info(g); center(s, g->name, 8 + D3(4), 384, 186, 4, TXT); if (uiMsg[0]) center(s, uiMsg, 8, 384, 212, 0, WARN); else center(s, g->vendor, 8, 384, 209, 1, DIM);
}
void ui_draw_top(Surf *s) {
  bg(s); header(s); Game *g = ui_game(); char b[96];
  if (!g) {
    const char *t = tab == T_SET ? T("Paramètres", "Settings") : !ngames ? T("Aucun jeu trouvé", "No games found") : uiSearch[0] ? T("Aucun résultat", "No results") : tab == T_FAV ? T("Aucun favori", "No favorites") : T("Aucune partie récente", "No recent games");
    const char *u = tab == T_SET ? T("Les jeux se placent sur la carte SD dans /jgl/games", "Games go on the SD card in /jgl/games") : !ngames ? T("Copie tes fichiers .jar dans /jgl/games sur la carte SD", "Copy your .jar files to /jgl/games on the SD card") : uiSearch[0] ? T("Appuie sur B pour effacer la recherche", "Press B to clear the search") : tab == T_FAV ? T("Ajoute un favori avec L (Options)", "Add a favorite with L (Options)") : T("Les jeux lancés apparaîtront ici", "Games you play will appear here");
    center(s, t, 0, 400, 108, 4, TXT); center(s, u, 0, 400, 136, 1, DIM); return; }
  if (uiCovers) { draw_covers(s, g); return; }
  load_info(g);
  int d3 = D3(5); g_rr(s, 14 + d3, 42, 137, 180, 8, 0x50000000); box(s, 12 + d3, 38, 137, 180, 8, LINE, th(0xff1c2f47));
  if (get_shot(g)) g_blit(s, shot, SHOT_W, SHOT_W, SHOT_H, 0, 22 + d3, 50, 0);
  else { g_rr(s, 22 + d3, 50, SHOT_W, SHOT_H, 4, th(0xff0b1524)); icon(s, g, 48 + d3, 86, 64); center(s, T("Pas encore joué", "Not played yet"), 22 + d3, SHOT_W, 176, 0, DIM); }
  int y = title(s, g->name, 160, 42, 232); y += 2;
  fiche(s, g, 160, 392, y);
  if (uiMsg[0]) { g_utf8(s, uiMsg, 160, 205, 0, WARN, 232); return; }
  if (g->fav) { box(s, 160, 201, 62, 18, 5, 0xff8a6a20, CLAIR ? 0xfffff3d0 : 0xff2a2414); center(s, T("Favori", "Favorite"), 160, 62, 204, 0, CLAIR ? 0xff7a5200 : GOLD); }
  box(s, 304, 201, 84, 18, 5, LINE, PANEL); for (int i = 0; i < 5; i++) star(s, 316 + i * 15, 210, i < g->stars ? GOLD : th(0xff3a4f68));
}
void ui_draw_loading(Surf *s) {
  ui_draw_top(s); g_fill(s, 0, 0, 400, 240, 0xa0000000); Game *g = ui_game(); box(s, 90, 92, 220, 56, 8, CYAN, PANEL);
  center(s, g ? g->name : "", 98, 204, 102, 3, TXT); center(s, T("Chargement...", "Loading..."), 98, 204, 123, 1, CYAN);
}
void ui_draw_home(Surf *s) { bg(s); center(s, "Java Game Launcher", 0, 320, 84, 4, TXT); center(s, T("Tes jeux de téléphone, sur 3DS", "Your phone games, on 3DS"), 0, 320, 108, 1, DIM); hint(s, 100, 146, 120, 32, "A", T("COMMENCER", "START"), 1); center(s, JGL_VERSION, 0, 320, 218, 0, th(0xff5f7892)); }

// ---------- ecran du bas
#define ROWH 26
#define LY 51
#define NSET 11
#define SROW 7 // reglages visibles a la fois
static int setScroll;
static const char *themeName[2][NTHEME] = {{"Bleu", "Violet", "Rouge", "Orange", "Vert", "Rose", "Lollipop", "Cyberpunk", "Noir", "Blanc", "B&W"}, {"Blue", "Purple", "Red", "Orange", "Green", "Pink", "Lollipop", "Cyberpunk", "Black", "White", "B&W"}};
static const char *sortName[2][NSORT] = {{"Par nom", "Par note", "Par temps de jeu", "Favoris d'abord"}, {"By name", "By rating", "By play time", "Favorites first"}};
static const char *setName[2][NSET] = {{"Langue / Language : Français", "Son des jeux", "Thème", "Vue des jeux", "Sons du menu", "Animations", "Musique", "Trier les jeux", "Actualiser la liste des jeux", "Revoir l'écran d'accueil", "Quitter JGL"}, {"Langue / Language: English", "Game sound", "Theme", "Game view", "Menu sounds", "Animations", "Music", "Sort games", "Refresh the game list", "Show the welcome screen", "Quit JGL"}};
#define NOPT 6
static const char *optName[2][NOPT] = {{"Taille d'écran", "Affichage", "Vitesse", "Qualité", "Favori", "Note"}, {"Screen size", "Display", "Speed", "Quality", "Favorite", "Rating"}};
#define BIG(g) ((g)->w >= 480 && (g)->h >= 480)
#define NKEY 7
static const char *keyName[2][NKEY] = {{"Bouton A", "Bouton B", "Bouton X", "Bouton Y", "Bouton L", "Bouton R", "Diagonales 1 3 7 9"}, {"A button", "B button", "X button", "Y button", "L button", "R button", "Diagonals 1 3 7 9"}};
static void arrows(Surf *s, int y, u32 c) { g_tri(s, 162, y + 8, 162, y + 20, 155, y + 14, c); g_tri(s, 292, y + 8, 292, y + 20, 299, y + 14, c); }
static char errLine[200], errCause[200]; static int errFatal, errKind;
enum { X_GAME, X_3D, X_MEM, X_NET, X_BRAND, X_MISS, X_JAR, X_QUICK };
void ui_err_begin(void) { errLine[0] = errCause[0] = 0; errFatal = 0; uiMsg[0] = 0; }
static int starts(const char *s, const char *p) { return !strncmp(s, p, strlen(p)); }
void ui_err_log(const char *b) {
  int f = starts(b, "EXCEPTION") || starts(b, "startApp") || starts(b, "Demarrage") || starts(b, "Cannot start") ? 2 : starts(b, "OutOfMem") ? 1 : 0;
  if (f > errFatal) { errFatal = f; snprintf(errLine, sizeof errLine, "%s", b); }
  if (!errCause[0] && (f == 1 || starts(b, "classe introuvable") || starts(b, "methode absente") || starts(b, "natif absent") || starts(b, "champ absent") || starts(b, "opcode"))) snprintf(errCause, sizeof errCause, "%s", b);
}
void ui_err_end(int code, int quit, int secs) {
  if (!(code || errFatal == 2 || (errFatal == 1 && !quit) || (!quit && secs < 4))) return;
  const char *e = errFatal ? errLine : "", *c = errCause; errKind = X_GAME;
  if (code == -3 || has(e, "MIDlet-1")) errKind = X_JAR; else if (code == -1 || has(e, "OutOfMemory") || starts(c, "OutOfMem")) errKind = X_MEM;
  else if (has(c, "m3g") || has(c, "mascot") || has(e, "m3g")) errKind = X_3D;
  else if (has(c, "wireless") || has(c, "bluetooth") || has(c, "microedition/io") || has(e, "ConnectionNotFound")) errKind = X_NET;
  else if (starts(c, "classe introuvable: com/")) errKind = X_BRAND; else if (c[0]) errKind = X_MISS; else if (!code && !errFatal) errKind = X_QUICK;
  if (!errLine[0] || (c[0] && errKind != X_GAME)) snprintf(errLine, sizeof errLine, "%s", c); if (code) snprintf(errLine, sizeof errLine, "code %d", code);
  panel = P_ERR;
}
static int wrap(Surf *s, const char *t, int x, int y, int w, int f, u32 c, int max) { // texte coupe aux espaces, au plus max lignes
  char a[200]; while (*t && max--) { int cut = 0, n = (int)strlen(t), i; if (n > 190) n = 190; for (i = 1; i <= n; i++) if (i == n || t[i] == ' ') { snprintf(a, i + 1, "%s", t); if (g_utf8w(a, f) > w) break; cut = i; } if (!cut) { g_utf8(s, t, x, y, f, c, w); return y + g_fonth(f); } snprintf(a, cut + 1, "%s", t); g_utf8(s, a, x, y, f, c, w); t += cut; while (*t == ' ') t++; y += g_fonth(f) + 1; }
  return y;
}
static void draw_err(Surf *s) {
  static const char *m[2][8] = {{"Le jeu a rencontré une erreur. Une autre taille d'écran peut suffire à le faire marcher.", "Ce jeu est en 3D. JGL ne gère pas encore les jeux Java en 3D.", "Pas assez de mémoire pour ce jeu. Une taille d'écran plus petite peut aider.", "Ce jeu utilise Internet, le Bluetooth ou les SMS, que JGL ne gère pas.", "Ce jeu est fait pour une marque de téléphone précise. Essaie une autre version du jeu.", "Ce jeu utilise une fonction Java que JGL n'a pas encore.", "Le fichier .jar est abîmé, ou ce n'est pas un jeu de téléphone.", "Le jeu s'est fermé tout de suite. Essaie une autre taille d'écran."},
    {"The game ran into an error. Another screen size may be enough to make it work.", "This is a 3D game. JGL does not support 3D Java games yet.", "Not enough memory for this game. A smaller screen size may help.", "This game uses the Internet, Bluetooth or SMS, which JGL does not support.", "This game was made for a specific phone brand. Try another version of it.", "This game uses a Java feature that JGL does not have yet.", "The .jar file is damaged, or it is not a phone game.", "The game closed right away. Try another screen size."}};
  Game *g = ui_game(); char b[64]; g_utf8(s, T("Problème avec le jeu", "Problem with the game"), 20, 24, 3, WARN, 0); if (g) g_utf8(s, g->name, 20, 43, 1, DIM, 280);
  wrap(s, m[jgl_lang][errKind], 20, 66, 280, 1, TXT, 4); if (errLine[0]) { g_utf8(s, T("Détail :", "Details:"), 20, 128, 0, DIM, 0); wrap(s, errLine, 20, 141, 280, 0, DIM, 2); }
  if (g) { snprintf(b, 64, T("Taille d'écran : %d×%d", "Screen size: %d×%d"), g->w, g->h); g_utf8(s, b, 20, 172, 0, CYAN, 0); }
  hint(s, 16, 192, 88, 26, "A", T("Réessayer", "Retry"), 0); hint(s, 108, 192, 108, 26, "X", T("Autre taille", "Other size"), 0); hint(s, 220, 192, 84, 26, "B", T("Fermer", "Close"), 0);
}
static void draw_panel(Surf *s) {
  float pa = uiAnim ? aPan : 1; g_fill(s, 0, 0, 320, 240, (u32)(0xb0 * pa) << 24); int off = (int)((1 - pa) * 226); Surf q = *s; q.px += off * s->w; q.y1 = 240 - off; s = &q; // le panneau monte du bas
  box(s, 8, 14, 304, 212, 8, LINE, th(0xff101f33)); Game *g = ui_game(); char b[64]; if (panel == P_ERR) { draw_err(s); return; }
  if (panel == P_OPT && g) {
    g_utf8(s, g->name, 20, 24, 3, TXT, 280);
    for (int i = 0; i < NOPT; i++) box(s, 16, 46 + i * 24, 288, 22, 6, LINE, PANEL); glow(s, 16, 46 + (int)((uiAnim ? aP : psel) * 24), 288, 22, 6);
    for (int i = 0; i < NOPT; i++) { int y = 46 + i * 24; g_utf8(s, optName[jgl_lang][i], 26, y + 4, 1, TXT, 0); arrows(s, y - 3, i == psel ? CYAN : DIM);
      if (i == 5) { for (int k = 0; k < 5; k++) star(s, 197 + k * 15, y + 11, k < g->stars ? GOLD : th(0xff3a4f68)); continue; }
      if (i == 0) snprintf(b, 64, "%d×%d", g->w, g->h); else if (i == 2) snprintf(b, 64, uiSpeed[g->speed] == 100 ? T("%d %% (normale)", "%d%% (normal)") : T("%d %%", "%d%%"), uiSpeed[g->speed]); center(s, i == 0 || i == 2 ? b : i == 1 ? modeName[jgl_lang][g->mode] : i == 3 ? !BIG(g) ? T("Normale", "Normal") : g->net ? T("Nette (lent)", "Sharp (slow)") : T("Rapide", "Fast") : g->fav ? T("Oui", "Yes") : T("Non", "No"), 166, 122, y + 4, 1, TXT); }
    hint(s, 110, 195, 100, 24, "B", T("Fermer", "Close"), 0);
  } else {
    if (!g) return; keys_default(g); g_utf8(s, T("Touches de ce jeu", "Keys for this game"), 20, 22, 3, TXT, 0); right(s, T("START : FPS    SELECT : stylet", "START: FPS    SELECT: stylus"), 300, 26, 0, DIM);
    for (int i = 0; i < NKEY; i++) box(s, 16, 44 + i * 21, 288, 19, 6, LINE, PANEL); glow(s, 16, 44 + (int)((uiAnim ? aP : psel) * 21), 288, 19, 6);
    for (int i = 0; i < NKEY; i++) { int y = 44 + i * 21; g_utf8(s, keyName[jgl_lang][i], 26, y + 3, 1, TXT, 0); arrows(s, y - 5, i == psel ? CYAN : DIM);
      center(s, i == 6 ? g->diag ? T("Oui", "Yes") : T("Non", "No") : actName[jgl_lang][act_of(g->key[i])], 166, 122, y + 3, 1, TXT); }
    hint(s, 20, 197, 120, 24, "B", T("Fermer", "Close"), 0); hint(s, 160, 197, 140, 24, "X", T("Par défaut", "Default"), 0);
  }
}
void ui_draw_bottom(Surf *s) {
  bg(s); char b[64]; static const char *tn[2][4] = {{"Tous", "Favoris", "Récents", "Réglages"}, {"All", "Favorites", "Recent", "Settings"}}; g_fill(s, 0, 0, 320, 25, BAR); g_fill(s, 0, 25, 320, 1, LINE);
  for (int i = 0; i < 4; i++) { if (i) snprintf(b, 64, "%s", tn[jgl_lang][i]); else snprintf(b, 64, "%s (%d)", tn[jgl_lang][0], ngames); center(s, b, i * 80, 80, 6, i == tab ? 3 : 1, i == tab ? CYAN : DIM); }
  g_fill(s, (int)((uiAnim ? aTab : tab) * 80) + 8, 24, 64, 2, CYAN);
  if (tab == T_SET) {
    float ss = uiAnim ? aSetScr : setScroll; s->y0 = 28; s->y1 = 213; for (int i = 0; i < NSET; i++) box(s, 10, 31 + (int)((i - ss) * 26), 296, 23, 6, LINE, PANEL); glow(s, 10, 31 + (int)(((uiAnim ? aSet : setSel) - ss) * 26), 296, 23, 6);
    g_rr(s, 311, 31, 4, 178, 2, th(0xff1c3048)); g_rr(s, 311, 31 + (int)(178 * ss / NSET), 4, 178 * SROW / NSET, 2, DIM);
    for (int i = 0; i < NSET; i++) { int y = 31 + (int)((i - ss) * 26); if (y < -26 || y > 240) continue; g_utf8(s, setName[jgl_lang][i], 22, y + 4, 1, TXT, 0);
      const char *v = i == 1 ? (!uiSound ? T("Non", "Off") : uiNoDsp ? T("dspfirm.cdc manquant", "dspfirm.cdc missing") : T("Oui", "On")) : i == 2 ? themeName[jgl_lang][uiTheme] : i == 3 ? uiCovers ? T("Jaquettes", "Covers") : T("Liste", "List") : i >= 4 && i <= 6 ? (i == 4 ? uiBips : i == 5 ? uiAnim : uiMusic) ? T("Oui", "On") : T("Non", "Off") : i == 7 ? sortName[jgl_lang][uiSort] : NULL; if (v) right(s, v, 298, y + 4, 1, i == 1 && uiSound && uiNoDsp ? WARN : CYAN); }
    s->y0 = 0; s->y1 = 240; hint(s, 216, 215, 100, 22, "A", T("CHOISIR", "SELECT"), 1); return; }
  box(s, 6, 29, 308, 18, 6, LINE, th(0xff0f1c2e)); g_arc(s, 13, 33, 7, 7, 0, 360, DIM, 0); g_line(s, 19, 40, 22, 43, DIM); g_utf8(s, uiSearch[0] ? uiSearch : T("Rechercher un jeu", "Search for a game"), 28, 32, 0, uiSearch[0] ? TXT : th(0xff5f7892), 270);
  if (uiCovers && nview) { // vue jaquettes : la fiche du jeu en bas
    Game *g = ui_game(); load_info(g); box(s, 46, 53, 228, 151, 8, LINE, PANEL); for (int i = 0; i < 2; i++) { int x = i ? 278 : 6; box(s, x, 93, 36, 70, 8, LINE, PANEL); if (i) g_tri(s, 290, 114, 290, 142, 304, 128, CYAN); else g_tri(s, 30, 114, 30, 142, 16, 128, CYAN); }
    fiche(s, g, 58, 268, 62); for (int i = 0; i < 5; i++) star(s, 64 + i * 15, 194, i < g->stars ? GOLD : th(0xff3a4f68)); if (g->fav) { g_utf8(s, T("Favori", "Favorite"), 148, 188, 0, CLAIR ? 0xff7a5200 : GOLD, 0); } snprintf(b, 64, "%d / %d", sel + 1, nview); right(s, b, 264, 188, 0, DIM);
  } else {
  fix_scroll(); float sc = uiAnim ? aScr : scroll; s->y0 = LY - 2; s->y1 = LY + NROW * ROWH; for (int i = 0; i < nview; i++) { int y = LY + (int)((i - sc) * ROWH); if (y > 0 && y < 240) g_fill(s, 8, y + ROWH - 1, 296, 1, th(0xff1c3048)); } if (nview) glow(s, 5, LY + (int)(((uiAnim ? aSel : sel) - sc) * ROWH), 300, ROWH - 1, 5);
  for (int r = 0; r < nview; r++) {
    int y = LY + (int)((r - sc) * ROWH), on = r == sel; if (y <= LY - ROWH || y >= LY + NROW * ROWH) continue; Game *g = &games[view[r]]; load_info(g);
    icon(s, g, 10, y + 2, 21); fmt_size(b, 64, g->size); int rx = 298; right(s, b, rx, y + 6, 0, on ? TXT : DIM); rx -= g_utf8w(b, 0) + 8; if (g->fav) { star(s, rx - 6, y + 13, GOLD); rx -= 16; }
    g_utf8(s, g->name, 37, y, 3, TXT, rx - 40); g_utf8(s, g->vendor[0] ? g->vendor : g->file, 37, y + 12, 0, on ? th(0xffc8e8f0) : DIM, rx - 40);
  }
  s->y0 = 0; s->y1 = 240; }
  if (!nview) center(s, T("Aucun jeu ici", "No games here"), 0, 320, 118, 1, DIM);
  if (nview > NROW && !uiCovers) { int H = NROW * ROWH, h = H * NROW / nview; if (h < 14) h = 14; g_rr(s, 311, LY, 4, H, 2, th(0xff1c3048)); g_rr(s, 311, LY + (H - h) * scroll / (nview - NROW), 4, h, 2, DIM); }
  g_fill(s, 0, 209, 320, 31, BAR); g_fill(s, 0, 209, 320, 1, LINE);
  hint(s, 4, 213, 72, 23, "L", "Options", 0); hint(s, 80, 213, 74, 23, "Y", T("Touches", "Keys"), 0); hint(s, 158, 213, 66, 23, "X", T("Cherche", "Search"), 0); hint(s, 228, 213, 88, 23, "A", T("LANCER", "PLAY"), 1);
  if (panel) draw_panel(s);
}
static void next_size(Game *g, int d) { int i; for (i = 0; i < NSIZE; i++) if (sizes[i][0] == g->w && sizes[i][1] == g->h) break; i = i == NSIZE ? 0 : (i + d + NSIZE) % NSIZE; g->w = sizes[i][0]; g->h = sizes[i][1]; g->det = 1; }
static void change(int d) {
  Game *g = ui_game(); if (!g) return;
  if (psel == 0) next_size(g, d); else if (psel == 1) g->mode = (g->mode + NMODE + d) % NMODE; else if (psel == 2) { int v = g->speed + d; g->speed = v < 0 ? 0 : v >= NSPEED ? NSPEED - 1 : v; } else if (psel == 3) { if (BIG(g)) g->net = !g->net; } else if (psel == 4) g->fav = !g->fav; else g->stars = (g->stars + 6 + d) % 6;
  ui_save(rootDir, g);
}
static void change_key(int d) {
  Game *g = ui_game(); if (!g) return; keys_default(g); g->keyed = 1; if (psel == 6) g->diag = !g->diag; else g->key[psel] = acts[(act_of(g->key[psel]) + NACT + d) % NACT]; ui_save(rootDir, g);
}
static void reset_keys(void) { Game *g = ui_game(); if (!g) return; g->keyed = 0; keys_default(g); ui_save(rootDir, g); }
static int close_panel(void) { panel = 0; if (tab == T_FAV || uiSort) build(); return UI_REDRAW; }
static int set_tab(int t) { tab = (t + 4) % 4; panel = 0; build(); return UI_REDRAW; }
static int set_do(void) {
  if (setSel == 0) { jgl_lang = !jgl_lang; save_lang(); for (int i = 0; i < ngames; i++) { Game *g = &games[i]; free(g->ipx); g->ipx = NULL; g->vendor[0] = g->icon[0] = 0; g->loaded = 0; } return UI_REDRAW; }
  if (setSel == 1) { uiSound = !uiSound; save_lang(); return UI_REDRAW; }
  if (setSel == 2) { uiTheme = (uiTheme + 1) % NTHEME; save_lang(); return UI_REDRAW; }
  if (setSel >= 3 && setSel <= 6) { static int *const vs[] = {&uiCovers, &uiBips, &uiAnim, &uiMusic}; int *v = vs[setSel - 3]; *v = !*v; save_lang(); return UI_REDRAW; }
  if (setSel == 7) { uiSort = (uiSort + 1) % NSORT; save_lang(); build(); return UI_REDRAW; }
  return setSel == 8 ? UI_RESCAN : setSel == 9 ? UI_HOME : UI_QUIT;
}
static int key_do(int k) {
  if (k == K_START) return UI_QUIT;
  uiMsg[0] = 0;
  if (panel == P_ERR) {
    if (k == K_B) return close_panel(); Game *g = ui_game(); if (!g) return UI_NONE;
    if (k == K_X) { next_size(g, 1); ui_save(rootDir, g); return UI_REDRAW; }
    if (k == K_A) { panel = 0; return UI_PLAY; } return UI_NONE; }
  if (panel) {
    if (k == K_B || k == (panel == P_OPT ? K_L : K_Y)) return close_panel();
    if (panel == P_OPT) { if (k == K_UP) psel = (psel + NOPT - 1) % NOPT; else if (k == K_DOWN) psel = (psel + 1) % NOPT; else if (k == K_LEFT) change(-1); else if (k == K_RIGHT || k == K_A) change(1); }
    else if (k == K_UP) psel = (psel + NKEY - 1) % NKEY; else if (k == K_DOWN) psel = (psel + 1) % NKEY; else if (k == K_LEFT) change_key(-1); else if (k == K_RIGHT || k == K_A) change_key(1); else if (k == K_X) reset_keys();
    return UI_REDRAW; }
  if (uiCovers && tab != T_SET) { // jaquettes : gauche/droite = jeu, haut/bas = onglet
    if (k == K_UP) return set_tab(tab - 1); if (k == K_DOWN) return set_tab(tab + 1);
    if (nview && (k == K_LEFT || k == K_RIGHT)) { sel = (sel + nview + (k == K_LEFT ? -1 : 1)) % nview; return UI_REDRAW; } }
  if (k == K_LEFT) return set_tab(tab - 1); if (k == K_RIGHT) return set_tab(tab + 1);
  if (tab == T_SET) { if (k == K_UP) setSel = (setSel + NSET - 1) % NSET; else if (k == K_DOWN) setSel = (setSel + 1) % NSET; else if (k == K_A) return set_do(); if (setSel < setScroll) setScroll = setSel; if (setSel >= setScroll + SROW) setScroll = setSel - SROW + 1; return UI_REDRAW; }
  if (k == K_Y) { if (!ui_game()) return UI_NONE; panel = P_KEYS; psel = 0; return UI_REDRAW; } if (k == K_X) return UI_SEARCH;
  if (k == K_B && uiSearch[0]) { uiSearch[0] = 0; build(); return UI_REDRAW; }
  if (!nview) return UI_NONE;
  if (k == K_UP) sel = (sel + nview - 1) % nview; else if (k == K_DOWN) sel = (sel + 1) % nview; else if (k == K_L) { panel = P_OPT; psel = 0; } else if (k == K_A) return UI_PLAY; else return UI_NONE;
  return UI_REDRAW;
}
static int touch_do(int x, int y) {
  if (panel == P_ERR) return y < 190 ? UI_NONE : key_do(x < 106 ? K_A : x < 218 ? K_X : K_B);
  if (panel) {
    if (panel == P_KEYS && y >= 193 && x >= 150) { reset_keys(); return UI_REDRAW; }
    if (y >= 193 || y < 14 || x < 8 || x > 312) return close_panel();
    if (panel == P_OPT && y >= 46 && y < 46 + NOPT * 24) { psel = (y - 46) / 24; if (x > 145) change(x < 227 ? -1 : 1); }
    else if (panel == P_KEYS && y >= 44 && y < 44 + NKEY * 21) { psel = (y - 44) / 21; if (x > 145) change_key(x < 227 ? -1 : 1); }
    return UI_REDRAW; }
  if (y < 26) return set_tab(x / 80);
  if (tab == T_SET) { for (int i = 0; i < SROW; i++) if (y >= 31 + i * 26 && y < 54 + i * 26) { setSel = setScroll + i; return set_do(); } return y >= 214 && x > 210 ? set_do() : UI_NONE; }
  if (y < 49) return UI_SEARCH;
  if (y >= 210) return key_do(x < 78 ? K_L : x < 156 ? K_Y : x < 226 ? K_X : K_A);
  if (uiCovers) return !nview ? UI_NONE : x < 46 ? key_do(K_LEFT) : x > 274 ? key_do(K_RIGHT) : UI_NONE;
  int i = scroll + (y - LY) / ROWH; if (y < LY || i >= nview) return UI_NONE;
  if (i == sel) return UI_PLAY; sel = i; uiMsg[0] = 0; return UI_REDRAW;
}
// entrees avec leur petit son
static int bip(int r, int k) { if (uiBips && r != UI_NONE) plat_bip(k == BIP_OK && r == UI_PLAY ? BIP_PLAY : k); return r; }
int ui_key(int k) { return bip(key_do(k), k == K_B || k == K_START ? BIP_BACK : k == K_UP || k == K_DOWN || k == K_LEFT || k == K_RIGHT ? BIP_MOVE : BIP_OK); }
int ui_touch(int x, int y) { return bip(touch_do(x, y), BIP_OK); }

// ---------- animations du launcher
static int glide(float *v, float t, float k) { float d = t - *v; if (!uiAnim || fabsf(d) < .012f) { int ch = *v != t; *v = t; return ch; } *v += d * k; return 1; }
int ui_tick(s64 now) {
  static s64 last; static int oT = -1; int dt = (int)(now - last), r = 0; if (dt >= 0 && dt < 33) return 0; last = now; if (dt < 0 || dt > 100) dt = 100;
  float k = 1 - expf(-dt / 70.f); if (glide(&aTab, (float)tab, k)) r |= 2;
  if (tab == T_SET) { if (glide(&aSet, (float)setSel, k)) r |= 2; if (glide(&aSetScr, (float)setScroll, k)) r |= 2; }
  else if (uiCovers) { if (nview) { float d = cov_d(sel); float t = aCov + d; if (glide(&aCov, t, k)) r |= 1; if (nview >= 5) { if (aCov < 0) aCov += nview; else if (aCov >= nview) aCov -= nview; } } }
  else { fix_scroll(); if (glide(&aSel, (float)sel, k)) r |= 2; if (glide(&aScr, (float)scroll, k)) r |= 2; }
  if (!panel) aPan = 0; else { if (aPan == 0) aP = (float)psel; if (glide(&aPan, 1, k * 1.2f > 1 ? 1 : k * 1.2f)) r |= 2; if (glide(&aP, (float)psel, k)) r |= 2; }
  if (uiAnim) { if (oT != uiTheme) { oT = uiTheme; fond_init(); } fond_move(dt); r |= 1; }
  return r;
}

// ---------- clavier tactile en jeu
typedef struct { s16 x, y, w, h; int k; const char *t, *sub, *en; } Key;
static const Key pad[] = {
  {4,4,100,38,-6,"Menu G","L","Menu L"},{110,4,100,38,-5,"OK","A"},{216,4,100,38,-7,"Menu D","R","Menu R"},
  {4,48,72,44,49,"1",""},{80,48,72,44,50,"2","abc"},{156,48,72,44,51,"3","def"},{4,96,72,44,52,"4","ghi"},{80,96,72,44,53,"5","jkl"},{156,96,72,44,54,"6","mno"},
  {4,144,72,44,55,"7","pqrs"},{80,144,72,44,56,"8","tuv"},{156,144,72,44,57,"9","wxyz"},{4,192,72,44,42,"*","X"},{80,192,72,44,48,"0","B"},{156,192,72,44,35,"#","Y"},
  {236,48,80,60,PAD_MODE,"Affichage","","Display"},{236,112,80,60,PAD_STYLUS,"Stylet","SELECT","Stylus"},{236,176,80,60,PAD_QUIT,"Quitter","","Quit"}};
void pad_draw(Surf *s, int pressed, int ask) {
  bg(s);
  for (size_t i = 0; i < sizeof pad / sizeof *pad; i++) {
    const Key *k = &pad[i]; int q = k->k == PAD_QUIT, dig = k->k > 0 && k->k < 1000, on = k->k == pressed; const char *t = q && ask ? T("Sûr ?", "Sure?") : jgl_lang && k->en ? k->en : k->t;
    if (on) g_rr(s, k->x, k->y, k->w, k->h, 8, CYAN); else if (q) box(s, k->x, k->y, k->w, k->h, 8, BW ? 0xffffffff : 0xffa04048, QUIT(ask)); else box(s, k->x, k->y, k->w, k->h, 8, k->k == -5 ? CYAN : LINE, dig ? th(0xff1b3048) : PANEL);
    int f = dig ? 4 : 3, sub = k->sub[0] != 0, hh = g_fonth(f) + (sub ? 11 : 0), y = k->y + (k->h - hh) / 2; u32 c = on ? INK : TXT;
    center(s, t, k->x, k->w, y, f, c); if (sub) center(s, k->sub, k->x, k->w, y + g_fonth(f) - 2, 0, on ? INK : DIM); }
}
int pad_hit(int x, int y) { for (size_t i = 0; i < sizeof pad / sizeof *pad; i++) if (x >= pad[i].x && x < pad[i].x + pad[i].w && y >= pad[i].y && y < pad[i].y + pad[i].h) return pad[i].k; return 0; }
// ---------- barre de commandes en mode stylet : le jeu ne prend jamais tout l'ecran du bas
static const Key bar[5] = {{0,0,0,0,PAD_KEYS,"Clavier","","Keypad"},{0,0,0,0,-6,"Menu G","L","Menu L"},{0,0,0,0,-7,"Menu D","R","Menu R"},{0,0,0,0,PAD_MODE,"Affichage","","Display"},{0,0,0,0,PAD_QUIT,"Quitter","","Quit"}};
void bar_draw(Surf *s, int col, int pressed, int ask) {
  g_fill(s, 0, 0, s->w, s->h, 0xff000000);
  if (col) g_fill(s, 320 - BAR_W, 0, BAR_W, 240, th(0xff070d18)); else g_fill(s, 0, 240 - BAR_H, 320, BAR_H, th(0xff070d18));
  for (int i = 0; i < 5; i++) {
    const Key *k = &bar[i]; int x = (col ? 320 - BAR_W : i * 64) + 2, y = (col ? i * 48 : 240 - BAR_H) + 2, w = 60, h = 44, q = k->k == PAD_QUIT, on = k->k == pressed; const char *t = q && ask ? T("Sûr ?", "Sure?") : T(k->t, k->en);
    if (on) g_rr(s, x, y, w, h, 8, CYAN); else if (q) box(s, x, y, w, h, 8, BW ? 0xffffffff : 0xffa04048, QUIT(ask)); else box(s, x, y, w, h, 8, i ? LINE : CYAN, PANEL);
    int sub = k->sub[0] != 0, hh = g_fonth(1) + (sub ? 11 : 0), ty = y + (h - hh) / 2; center(s, t, x, w, ty, 1, on ? INK : TXT); if (sub) center(s, k->sub, x, w, ty + g_fonth(1) - 2, 0, on ? INK : DIM); }
}
int bar_hit(int col, int x, int y) { if (col ? x < 320 - BAR_W : y < 240 - BAR_H) return 0; int i = col ? y / 48 : x / 64; return i < 0 || i > 4 ? 0 : bar[i].k; }
