// Dessin logiciel dans des surfaces ARGB 32 bits
#include "vm.h"
#include "font_data.h"
#include <math.h>

static __inline u32 blend(u32 d, u32 s) {
  u32 a = s >> 24; if (a == 255) return s; if (!a) return d;
  a += a >> 7; u32 rb = d & 0xff00ff, g = d & 0xff00;
  rb += (((s & 0xff00ff) - rb) * a) >> 8; g += (((s & 0xff00) - g) * a) >> 8;
  u32 da = d >> 24; da += ((255 - da) * a) >> 8;
  return da << 24 | (rb & 0xff00ff) | (g & 0xff00);
}
static __inline void hline(Surf *s, int xa, int xb, int y, u32 c) { // [xa, xb[
  if (y < s->y0 || y >= s->y1) return; if (xa < s->x0) xa = s->x0; if (xb > s->x1) xb = s->x1;
  u32 *p = s->px + y * s->w; if (c >> 24 == 255) { u32 *d = p + xa, *e = p + xb; for (; e - d >= 8; d += 8) { d[0] = c; d[1] = c; d[2] = c; d[3] = c; d[4] = c; d[5] = c; d[6] = c; d[7] = c; } while (d < e) *d++ = c; } else for (; xa < xb; xa++) p[xa] = blend(p[xa], c);
}
static __inline void dot(Surf *s, int x, int y, u32 c) { if (x >= s->x0 && x < s->x1 && y >= s->y0 && y < s->y1) { u32 *p = s->px + y * s->w + x; *p = blend(*p, c); } }
void g_fill(Surf *s, int x, int y, int w, int h, u32 c) {
  if (w <= 0 || h <= 0) return;
  int yb = y + h > s->y1 ? s->y1 : y + h; if (y < s->y0) y = s->y0;
  for (; y < yb; y++) hline(s, x, x + w, y, c);
}
void g_line(Surf *s, int x0, int y0, int x1, int y1, u32 c) {
  if (y0 == y1) { if (x0 > x1) { int t = x0; x0 = x1; x1 = t; } hline(s, x0, x1 + 1, y0, c); return; }
  if (x0 == x1) { g_fill(s, x0, y0 < y1 ? y0 : y1, 1, abs(y1 - y0) + 1, c); return; }
  if (abs(x0) > 8000 || abs(x1) > 8000 || abs(y0) > 8000 || abs(y1) > 8000) return;
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (;;) { dot(s, x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
}
void g_arc(Surf *s, int x, int y, int w, int h, int st, int ext, u32 c, int fill) {
  if (w < 0 || h < 0 || !ext) return;
  if (ext < 0) { st += ext; ext = -ext; } st %= 360; if (st < 0) st += 360;
  int full = ext >= 360; float pi = 3.14159265f;
  if (!fill) {
    float rx = w / 2.f, ry = h / 2.f, cx = x + rx, cy = y + ry; int n = (int)((w + h) * 1.6f) + 8; if (n > 2000) n = 2000; if (full) ext = 360;
    int px = 0, py = 0;
    for (int i = 0; i <= n; i++) { float a = (st + ext * (float)i / n) * pi / 180; int qx = (int)floorf(cx + cosf(a) * rx + .5f), qy = (int)floorf(cy - sinf(a) * ry + .5f);
      if (i && (qx != px || qy != py)) { if (abs(qx - px) < 2 && abs(qy - py) < 2) dot(s, qx, qy, c); else g_line(s, px, py, qx, qy, c); } else if (!i) dot(s, qx, qy, c);
      px = qx; py = qy; }
    return;
  }
  if (!w || !h) return;
  float rx = w / 2.f, ry = h / 2.f, cx = x + rx, cy = y + ry;
  float a0 = st * pi / 180, a1 = (st + ext) * pi / 180, ux = cosf(a0), uy = -sinf(a0), vx = cosf(a1), vy = -sinf(a1);
  for (int j = y < s->y0 ? s->y0 : y; j < y + h && j < s->y1; j++) {
    float dy = (j + .5f - cy) / ry, k = 1 - dy * dy; if (k <= 0) continue;
    float hw = sqrtf(k) * rx; int xa = (int)floorf(cx - hw + .5f), xb = (int)floorf(cx + hw + .5f);
    if (full) { hline(s, xa, xb, j, c); continue; }
    float Y = dy;
    for (int i = xa; i < xb; i++) { float X = (i + .5f - cx) / rx, s0 = ux * Y - uy * X, s1 = vx * Y - vy * X; // s0<=0 : apres le debut (sens direct)
      int in = ext <= 180 ? (s0 <= 0 && s1 >= 0) : !(s0 > 0 && s1 < 0); if (in) dot(s, i, j, c); }
  }
}
void g_round(Surf *s, int x, int y, int w, int h, int r, u32 c) {
  if (w <= 0 || h <= 0) return; if (r * 2 > w) r = w / 2; if (r * 2 > h) r = h / 2;
  for (int j = 0; j < h; j++) { int in = 0, d = j < r ? r - j : j >= h - r ? j - (h - r) + 1 : 0;
    if (d) { float f = d - .5f; in = r - (int)(sqrtf((float)(r * r) - f * f) + .5f); }
    hline(s, x + in, x + w - in, y + j, c); }
}
void g_tri(Surf *s, int x0, int y0, int x1, int y1, int x2, int y2, u32 c) {
  int t;
#define SW(a, b) (t = a, a = b, b = t)
  if (y0 > y1) { SW(x0, x1); SW(y0, y1); } if (y1 > y2) { SW(x1, x2); SW(y1, y2); } if (y0 > y1) { SW(x0, x1); SW(y0, y1); }
  int ya = y0 < s->y0 ? s->y0 : y0, yb = y2 >= s->y1 ? s->y1 - 1 : y2;
  if (y0 == y2) { int a = x0 < x1 ? x0 : x1, b = x0 > x1 ? x0 : x1; if (x2 < a) a = x2; if (x2 > b) b = x2; hline(s, a, b + 1, y0, c); return; }
  for (int y = ya; y <= yb; y++) {
    int a = x0 + (int)((s64)(x2 - x0) * (y - y0) / (y2 - y0)), b;
    if (y < y1) b = x0 + (int)((s64)(x1 - x0) * (y - y0) / (y1 - y0)); else b = y2 == y1 ? x1 : x1 + (int)((s64)(x2 - x1) * (y - y1) / (y2 - y1));
    if (a > b) SW(a, b); hline(s, a, b + 1, y, c); }
}
// tr = constantes Sprite.TRANS_* de MIDP ; w,h = taille dans la source
void g_blit(Surf *s, const u32 *src, int stride, int w, int h, int tr, int dx, int dy, int alpha) {
  int dw = tr >= 4 ? h : w, dh = tr >= 4 ? w : h, base, di, dj;
  switch (tr) {
    case 1: base = (h - 1) * stride; di = 1; dj = -stride; break;
    case 2: base = w - 1; di = -1; dj = stride; break;
    case 3: base = (h - 1) * stride + w - 1; di = -1; dj = -stride; break;
    case 4: base = 0; di = stride; dj = 1; break;
    case 5: base = (h - 1) * stride; di = -stride; dj = 1; break;
    case 6: base = w - 1; di = stride; dj = -1; break;
    case 7: base = (h - 1) * stride + w - 1; di = -stride; dj = -1; break;
    default: base = 0; di = 1; dj = stride;
  }
  int i0 = s->x0 > dx ? s->x0 - dx : 0, i1 = dx + dw > s->x1 ? s->x1 - dx : dw, j0 = s->y0 > dy ? s->y0 - dy : 0, j1 = dy + dh > s->y1 ? s->y1 - dy : dh;
  if (i0 >= i1) return;
  for (int j = j0; j < j1; j++) {
    u32 *d = s->px + (dy + j) * s->w + dx + i0; const u32 *p = src + base + j * dj + i0 * di; int n = i1 - i0;
    if (di == 1) { // cas courant : 8 pixels a la fois, en preparant la suite de la memoire
#ifdef __GNUC__
#define PLD(q) __builtin_prefetch(q)
#else
#define PLD(q) (void)(q)
#endif
#define PA(k) d[k] = p[k] | 0xff000000;
#define PB(k) { u32 v = p[k]; if (v >= 0xff000000) d[k] = v; else if (v >> 24) d[k] = blend(d[k], v); }
      PLD(p); PLD(p + 8);
      if (!alpha) { for (; n >= 8; n -= 8, d += 8, p += 8) { PLD(p + 24); PA(0) PA(1) PA(2) PA(3) PA(4) PA(5) PA(6) PA(7) } for (; n > 0; n--, d++, p++) PA(0) }
      else { for (; n >= 8; n -= 8, d += 8, p += 8) { PLD(p + 24); PB(0) PB(1) PB(2) PB(3) PB(4) PB(5) PB(6) PB(7) } for (; n > 0; n--, d++, p++) PB(0) }
      continue;
    }
    if (!alpha) for (; n--; d++, p += di) *d = *p | 0xff000000;
    else for (; n--; d++, p += di) { u32 v = *p; if (v >= 0xff000000) *d = v; else if (v >> 24) *d = blend(*d, v); }
  }
}
// destination un point sur deux : chaque point (X,Y) montre le point (2X,2Y) de l'image complete
void g_blit_half(Surf *s, const u32 *src, int stride, int w, int h, int tr, int dx, int dy, int alpha) {
  int dw = tr >= 4 ? h : w, dh = tr >= 4 ? w : h, base = 0, di = 1, dj = stride;
  switch (tr) {
    case 1: base = (h - 1) * stride; dj = -stride; break;
    case 2: base = w - 1; di = -1; break;
    case 3: base = (h - 1) * stride + w - 1; di = -1; dj = -stride; break;
    case 4: di = stride; dj = 1; break;
    case 5: base = (h - 1) * stride; di = -stride; dj = 1; break;
    case 6: base = w - 1; di = stride; dj = -1; break;
    case 7: base = (h - 1) * stride + w - 1; di = -stride; dj = -1; break;
  }
  int xa = (dx + 1) >> 1, xb = (dx + dw + 1) >> 1, ya = (dy + 1) >> 1, yb = (dy + dh + 1) >> 1;
  if (xa < s->x0) xa = s->x0; if (xb > s->x1) xb = s->x1; if (ya < s->y0) ya = s->y0; if (yb > s->y1) yb = s->y1; if (xa >= xb) return;
  const u32 *p0 = src + base + (xa * 2 - dx) * di; int st = di * 2;
  for (int Y = ya; Y < yb; Y++) {
    u32 *d = s->px + Y * s->w + xa; const u32 *p = p0 + (Y * 2 - dy) * dj; int n = xb - xa;
    if (!alpha) for (; n--; d++, p += st) *d = *p | 0xff000000;
    else for (; n--; d++, p += st) { u32 v = *p; if (v >= 0xff000000) *d = v; else if (v >> 24) *d = blend(*d, v); }
  }
}
// source stockee un point sur deux (toujours opaque) ; sx, sy, w, h en points complets
void g_blit_src2(Surf *s, const u32 *src, int sw, int sx, int sy, int w, int h, int tr, int dx, int dy, int half) {
  int dw = tr >= 4 ? h : w, dh = tr >= 4 ? w : h, xa = (dx + half) >> half, xb = (dx + dw + half) >> half, ya = (dy + half) >> half, yb = (dy + dh + half) >> half;
  if (xa < s->x0) xa = s->x0; if (xb > s->x1) xb = s->x1; if (ya < s->y0) ya = s->y0; if (yb > s->y1) yb = s->y1; if (xa >= xb) return;
  for (int Y = ya; Y < yb; Y++) {
    int j = (Y << half) - dy; u32 *d = s->px + Y * s->w + xa;
    if (!tr && half) { memcpy(d, src + ((sy + j) >> 1) * sw + ((sx + xa * 2 - dx) >> 1), (xb - xa) * 4); continue; }
    for (int X = xa; X < xb; X++) { int i = (X << half) - dx, u, v;
      switch (tr) { case 1: u = i; v = h - 1 - j; break; case 2: u = w - 1 - i; v = j; break; case 3: u = w - 1 - i; v = h - 1 - j; break; case 4: u = j; v = i; break; case 5: u = j; v = h - 1 - i; break; case 6: u = w - 1 - j; v = i; break; case 7: u = w - 1 - j; v = h - 1 - i; break; default: u = i; v = j; }
      *d++ = src[((sy + v) >> 1) * sw + ((sx + u) >> 1)] | 0xff000000; }
  }
}
// ---------- texte
static const Glyph *const gtab[] = {glyphs0, glyphs1, glyphs2, glyphs3, glyphs4}; static const u8 *const btab[] = {bits0, bits1, bits2, bits3, bits4};
static const Glyph *glyph(int f, u32 c) {
  const Glyph *g = gtab[f]; if (c >= 32 && c < 127) return g + c - 32; if (c >= 160 && c < 256) return g + 95 + c - 160;
  if (c < 32) return NULL; for (int i = 191; i < NGLYPH; i++) if (g[i].ch == c) return g + i; return g + '?' - 32;
}
static int putg(Surf *s, u32 ch, int x, int y, int f, u32 c) {
  const Glyph *g = glyph(f, ch); if (!g) return 0; const u8 *b = btab[f] + g->off;
  int gx = x + g->x, gy = y + g->y;
  for (int j = 0; j < g->h; j++) for (int i = 0; i < g->w; i++) { u32 a = *b++; if (a) dot(s, gx + i, gy + j, (c & 0xffffff) | a << 24); }
  return g->adv;
}
int g_text(Surf *s, const u16 *t, int n, int x, int y, int f, u32 c) { int o = x; for (int i = 0; i < n; i++) x += putg(s, t[i], x, y, f, c); return x - o; }
void g_text_half(Surf *s, const u16 *t, int n, int x, int y, int f, u32 c) {
  for (int i = 0; i < n; i++) {
    const Glyph *g = glyph(f, t[i]); if (!g) continue; const u8 *b = btab[f] + g->off; int gx = x + g->x, gy = y + g->y; x += g->adv;
    for (int Y = gy >> 1; Y <= (gy + g->h - 1) >> 1; Y++) for (int X = gx >> 1; X <= (gx + g->w - 1) >> 1; X++) {
      u32 a = 0; for (int k = 0; k < 4; k++) { int i2 = X * 2 + (k & 1) - gx, j2 = Y * 2 + (k >> 1) - gy; if (i2 >= 0 && j2 >= 0 && i2 < g->w && j2 < g->h) a += b[j2 * g->w + i2]; }
      a = a * 3 >> 3; if (a > 255) a = 255; if (a) dot(s, X, Y, (c & 0xffffff) | a << 24); }
  }
}
int g_textw(const u16 *t, int n, int f) { int w = 0; for (int i = 0; i < n; i++) { const Glyph *g = glyph(f, t[i]); if (g) w += g->adv; } return w; }
int g_fonth(int f) { return fontH[f]; }
int g_fontbase(int f) { return fontB[f]; }
static u32 u8next(const char **t) {
  const u8 *p = (const u8*)*t; u32 c = *p++;
  if (c >= 0xe0 && *p) { c = (c & 15) << 12 | (u32)(*p++ & 63) << 6; if (*p) c |= *p++ & 63; } else if (c >= 0xc0 && *p) c = (c & 31) << 6 | (*p++ & 63);
  *t = (const char*)p; return c;
}
int g_utf8w(const char *t, int f) { int w = 0; while (*t) { const Glyph *g = glyph(f, u8next(&t)); if (g) w += g->adv; } return w; }
int g_utf8(Surf *s, const char *t, int x, int y, int f, u32 c, int maxw) { // coupe avec ... si trop long
  int o = x, cut = maxw && g_utf8w(t, f) > maxw, lim = maxw - (cut ? g_utf8w("...", f) : 0);
  while (*t) { u32 ch = u8next(&t); const Glyph *g = glyph(f, ch); if (cut && g && x - o + g->adv > lim) break; x += putg(s, ch, x, y, f, c); }
  if (cut) for (int i = 0; i < 3; i++) x += putg(s, '.', x, y, f, c);
  return x - o;
}
// rectangle arrondi anticrenele (interface du launcher)
void g_rr(Surf *s, int x, int y, int w, int h, int r, u32 c) {
  if (r * 2 > w) r = w / 2; if (r * 2 > h) r = h / 2;
  g_fill(s, x, y + r, w, h - 2 * r, c);
  for (int j = 0; j < r; j++) {
    hline(s, x + r, x + w - r, y + j, c); hline(s, x + r, x + w - r, y + h - 1 - j, c);
    for (int i = 0; i < r; i++) {
      float dx = r - i - .5f, dy = r - j - .5f, k = r - sqrtf(dx * dx + dy * dy) + .5f; if (k <= 0) continue;
      u32 q = k >= 1 ? c : (c & 0xffffff) | (u32)((c >> 24) * k) << 24;
      dot(s, x + i, y + j, q); dot(s, x + w - 1 - i, y + j, q); dot(s, x + i, y + h - 1 - j, q); dot(s, x + w - 1 - i, y + h - 1 - j, q);
    }
  }
}
