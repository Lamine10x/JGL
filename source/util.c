#include "vm.h"
int jgl_lang;
// ---------- taille d'ecran attendue par le jeu : deduite de ses dessins plein ecran (rectangles partant de 0,0)
const s16 scr_sizes[][2] = {{240,320},{176,220},{176,208},{128,160},{128,128},{132,176},{208,208},{240,240},{240,400},{240,432},{320,240},{400,240},{320,480},{352,416},{360,640},{480,640},{480,800},{480,854},{640,360},{640,480},{800,480}};
const int NSIZE = sizeof scr_sizes / sizeof *scr_sizes; int scr_guess = -1, scr_half; static int hits[32], hown, hn, exn; static u16 exr[64], exb[64];
void scr_reset(void) { memset(hits, 0, sizeof hits); memset(exr, 0, sizeof exr); memset(exb, 0, sizeof exb); hown = hn = exn = 0; scr_guess = -1; }
static int pct(const u16 *h) { int n = 0, lim = exn - exn / 40; for (int i = 0; i < 64; i++) if ((n += h[i]) >= lim) return i * 16; return 1024; } // bord que 97,5 % des dessins ne depassent pas
void scr_draw(int x, int y, int w, int h) { if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w >= 1024 || y + h >= 1024 || exn >= 60000) return; exn++; exr[(x + w) >> 4]++; exb[(y + h) >> 4]++; }
void scr_hint(int w, int h) {
  if (w == scrW && h == scrH) hown++; else for (int i = 0; i < NSIZE; i++) if (scr_sizes[i][0] == w && scr_sizes[i][1] == h) hits[i]++;
  if (++hn % 50 || scr_guess >= 0) return;
  int p = -1; for (int i = 0; i < NSIZE; i++) { int big = scr_sizes[i][0] > scrW || scr_sizes[i][1] > scrH; if (hits[i] >= 20 && (big ? hits[i] * 10 >= hown : hits[i] > hown * 3) && (p < 0 || hits[i] > hits[p])) p = i; }
  if (p < 0) return; scr_guess = p; if (scr_sizes[p][0] < scrW && scr_sizes[p][1] < scrH) return;
  int r = pct(exr), b = pct(exb), area = 0; // le jeu deborde peut-etre de cette taille : plus petite taille connue qui contient ses dessins
  for (int i = 0; i < NSIZE; i++) { int W = scr_sizes[i][0], H = scr_sizes[i][1]; if ((W > H) == (scr_sizes[p][0] > scr_sizes[p][1]) && W >= scr_sizes[p][0] && H >= scr_sizes[p][1] && W >= r - 8 && H >= b - 8 && (!area || W * H < area)) { area = W * H; scr_guess = i; } }
}
// ---------- inflate
typedef struct { const u8 *in; u32 n, p, bb; int bc; } BS;
static u32 bits(BS *b, int k) { while (b->bc < k) { b->bb |= (u32)(b->p < b->n ? b->in[b->p] : 0) << b->bc; b->p++; b->bc += 8; }
  u32 r = b->bb & ((1u << k) - 1); b->bb >>= k; b->bc -= k; return r; }
#define FB 9
typedef struct { u16 cnt[16], sym[288], fast[1 << FB]; } Huff;   // fast: sym<<4 | len
static void hbuild(Huff *h, const u8 *len, int n) {
  u16 off[16], code = 0, next[16]; memset(h->cnt, 0, sizeof h->cnt); memset(h->fast, 0, sizeof h->fast);
  for (int i = 0; i < n; i++) h->cnt[len[i]]++;
  h->cnt[0] = 0; off[1] = 0; next[0] = 0;
  for (int i = 1; i < 16; i++) { code = (code + h->cnt[i - 1]) << 1; next[i] = code; if (i < 15) off[i + 1] = off[i] + h->cnt[i]; }
  for (int i = 0; i < n; i++) if (len[i]) { int l = len[i]; h->sym[off[l]++] = i; int c = next[l]++;
    if (l <= FB) { int r = 0; for (int k = 0; k < l; k++) r |= ((c >> k) & 1) << (l - 1 - k);
      for (; r < (1 << FB); r += 1 << l) h->fast[r] = (u16)(i << 4 | l); } }
}
static int hdec(BS *b, Huff *h) {
  while (b->bc < 16) { b->bb |= (u32)(b->p < b->n ? b->in[b->p] : 0) << b->bc; b->p++; b->bc += 8; }
  int e = h->fast[b->bb & ((1 << FB) - 1)];
  if (e) { b->bb >>= e & 15; b->bc -= e & 15; return e >> 4; }
  int code = 0, first = 0, idx = 0;
  for (int l = 1; l < 16; l++) { code |= b->bb & 1; b->bb >>= 1; b->bc--; int c = h->cnt[l];
    if (code - c < first) return h->sym[idx + code - first];
    idx += c; first = (first + c) << 1; code <<= 1; }
  return -1;
}
int inflate_raw(const u8 *in, u32 inlen, u8 *out, u32 outlen) {
  static const u16 lb[] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
  static const u8 le[] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
  static const u16 db[] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
  static const u8 ord[] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
  static Huff hl, hd; BS b = {in, inlen, 0, 0, 0}; u32 o = 0; int last;
  do {
    last = bits(&b, 1); int type = bits(&b, 2); u8 len[320];
    if (type == 0) {
      b.p -= b.bc >> 3; b.bb = 0; b.bc = 0; if (b.p + 4 > b.n) return -1;
      u32 l = b.in[b.p] | b.in[b.p + 1] << 8; b.p += 4; if (b.p + l > b.n) return -1;
      if (l > outlen - o) l = outlen - o; memcpy(out + o, in + b.p, l); o += l; b.p += l; continue;
    }
    if (type == 1) { for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
      hbuild(&hl, len, 288); memset(len, 5, 30); hbuild(&hd, len, 30); }
    else if (type == 2) {
      int nl = bits(&b, 5) + 257, nd = bits(&b, 5) + 1, nc = bits(&b, 4) + 4; memset(len, 0, 19);
      for (int i = 0; i < nc; i++) len[ord[i]] = bits(&b, 3);
      hbuild(&hl, len, 19);
      for (int i = 0; i < nl + nd;) { int s = hdec(&b, &hl); if (s < 0) return -1;
        if (s < 16) len[i++] = s; else { int v = 0, r; if (s == 16) { if (!i) return -1; v = len[i - 1]; r = 3 + bits(&b, 2); }
          else r = s == 17 ? 3 + bits(&b, 3) : 11 + bits(&b, 7);
          if (i + r > nl + nd) return -1; while (r--) len[i++] = v; } }
      hbuild(&hd, len + nl, nd); hbuild(&hl, len, nl);
    } else return -1;
    for (;;) { int s = hdec(&b, &hl); if (s < 0 || b.p > b.n + 8) return -1;
      if (s < 256) { if (o < outlen) out[o++] = s; else return o; }
      else if (s == 256) break;
      else { s -= 257; if (s > 28) return -1; u32 l = lb[s] + bits(&b, le[s]); int d = hdec(&b, &hd); if (d < 0 || d > 29) return -1;
        u32 dist = db[d] + bits(&b, d < 2 ? 0 : (d >> 1) - 1); if (dist > o) return -1;
        if (l > outlen - o) l = outlen - o; while (l--) { out[o] = out[o - dist]; o++; } } }
  } while (!last);
  return o;
}
// ---------- zip
#define R2(p) ((u32)(p)[0] | (u32)(p)[1] << 8)
#define R4(p) (R2(p) | R2((p) + 2) << 16)
int zip_open(Zip *z, const char *path) {
  memset(z, 0, sizeof *z); if (!(z->f = fopen(path, "rb"))) return -1;
  fseek(z->f, 0, SEEK_END); long sz = ftell(z->f), t = sz < 66000 ? sz : 66000; u8 *b = malloc(t + 1);
  fseek(z->f, sz - t, SEEK_SET); fread(b, 1, t, z->f); long i;
  for (i = t - 22; i >= 0; i--) if (R4(b + i) == 0x06054b50) break;
  if (i < 0) { free(b); zip_close(z); return -1; }
  int n = R2(b + i + 10); u32 cs = R4(b + i + 12), co = R4(b + i + 16); free(b);
  if (co > (u32)sz || cs > (u32)sz) { zip_close(z); return -1; }
  b = malloc(cs + 1); fseek(z->f, co, SEEK_SET); cs = fread(b, 1, cs, z->f);
  z->e = calloc(n + 1, sizeof(ZipEnt)); u8 *p = b, *end = b + cs;
  while (z->n < n && p + 46 <= end && R4(p) == 0x02014b50) {
    u32 nl = R2(p + 28); if (p + 46 + nl > end) break; ZipEnt *e = &z->e[z->n++];
    e->method = R2(p + 10); e->csize = R4(p + 20); e->usize = R4(p + 24); e->off = R4(p + 42);
    e->name = malloc(nl + 1); memcpy(e->name, p + 46, nl); e->name[nl] = 0;
    p += 46 + nl + R2(p + 30) + R2(p + 32);
  }
  free(b); return 0;
}
void zip_close(Zip *z) { for (int i = 0; i < z->n; i++) free(z->e[i].name); free(z->e); if (z->f) fclose(z->f); memset(z, 0, sizeof *z); }
static int ieq(const char *a, const char *b) { for (; *a && *b; a++, b++) { int x = *a, y = *b; if (x >= 'A' && x <= 'Z') x += 32; if (y >= 'A' && y <= 'Z') y += 32; if (x != y) return 0; } return *a == *b; }
u8 *zip_read(Zip *z, const char *name, u32 *size) {
  if (!z->f) return NULL; ZipEnt *e = NULL;
  for (int i = 0; i < z->n && !e; i++) if (!strcmp(z->e[i].name, name)) e = &z->e[i];
  for (int i = 0; i < z->n && !e; i++) if (ieq(z->e[i].name, name)) e = &z->e[i];
  if (!e || e->usize > 32u << 20) return NULL;
  u8 h[30]; fseek(z->f, e->off, SEEK_SET); if (fread(h, 1, 30, z->f) != 30) return NULL;
  fseek(z->f, R2(h + 26) + R2(h + 28), SEEK_CUR);
  u8 *c = malloc(e->csize + 1), *o; if (!c) return NULL;
  u32 got = fread(c, 1, e->csize, z->f);
  if (e->method == 0) { o = c; *size = got; }
  else { o = malloc(e->usize + 1); int r = o ? inflate_raw(c, got, o, e->usize) : -1; free(c); if (r < 0) { free(o); return NULL; } *size = r; }
  o[*size] = 0; return o;
}
char *manifest_get(const char *mf, const char *key) {
  size_t k = strlen(key);
  for (const char *p = mf; p && *p; p = strchr(p, '\n'), p = p ? p + 1 : p)
    if (!strncmp(p, key, k) && p[k] == ':') {
      p += k + 1; while (*p == ' ') p++; char *o = malloc(strlen(p) + 1), *w = o;
      while (*p) { if (*p == '\r') { p++; continue; } if (*p == '\n') { if (p[1] == ' ') { p += 2; continue; } break; } *w++ = *p++; }
      while (w > o && w[-1] == ' ') w--; *w = 0; return o;
    }
  return NULL;
}
// ---------- png
#define B4(p) ((u32)(p)[0] << 24 | (u32)(p)[1] << 16 | (u32)(p)[2] << 8 | (p)[3])
int png_size(const u8 *d, u32 len, int *w, int *h) {
  if (len < 33 || memcmp(d, "\x89PNG\r\n\x1a\n", 8)) return -1; *w = B4(d + 16); *h = B4(d + 20);
  return (*w < 1 || *h < 1 || *w > 4096 || *h > 4096) ? -1 : 0;
}
int png_decode(const u8 *d, u32 len, u32 *out, int *alpha) {
  int w, h; if (png_size(d, len, &w, &h)) return -1;
  int bd = d[24], ct = d[25], il = d[28], ch = ct == 2 ? 3 : ct == 4 ? 2 : ct == 6 ? 4 : 1;
  u32 pal[256]; for (int i = 0; i < 256; i++) pal[i] = 0xff000000; s32 key[3] = {-1, -1, -1};
  u8 *z = malloc(len); u32 zn = 0; if (!z) return -1; *alpha = ct >= 4;
  for (u32 p = 8; p + 8 <= len;) { u32 l = B4(d + p); const u8 *t = d + p + 4, *c = t + 4; if (l > len - p - 8) l = len - p - 8;
    if (!memcmp(t, "IDAT", 4)) { memcpy(z + zn, c, l); zn += l; }
    else if (!memcmp(t, "PLTE", 4)) for (u32 i = 0; i < l / 3 && i < 256; i++) pal[i] = (pal[i] & 0xff000000) | c[i*3] << 16 | c[i*3+1] << 8 | c[i*3+2];
    else if (!memcmp(t, "tRNS", 4)) { *alpha = 1; if (ct == 3) for (u32 i = 0; i < l && i < 256; i++) pal[i] = (pal[i] & 0xffffff) | (u32)c[i] << 24;
      else for (int i = 0; i < (ct ? 3 : 1) && i * 2 + 1 < (int)l; i++) key[i] = c[i*2] << 8 | c[i*2+1]; }
    else if (!memcmp(t, "IEND", 4)) break;
    p += 12 + l; }
  static const u8 ax[] = {0,4,0,2,0,1,0}, ay[] = {0,0,4,0,2,0,1}, dx[] = {8,8,4,4,2,2,1}, dy[] = {8,8,8,4,4,2,2};
  int bpp = bd * ch, bytes = (bpp + 7) / 8; u32 total = 0;
  for (int ps = 0; ps < (il ? 7 : 1); ps++) { int pw = il ? (w - ax[ps] + dx[ps] - 1) / dx[ps] : w, ph = il ? (h - ay[ps] + dy[ps] - 1) / dy[ps] : h;
    if (pw > 0 && ph > 0) total += ph * (1 + (pw * bpp + 7) / 8); }
  u8 *raw = calloc(1, total + 1); if (!raw || zn < 3) { free(z); free(raw); return -1; }
  if (inflate_raw(z + 2, zn - 2, raw, total) < 0) { free(z); free(raw); return -1; }
  free(z); u8 *r = raw; memset(out, 0, (size_t)w * h * 4);
  for (int ps = 0; ps < (il ? 7 : 1); ps++) {
    int pw = il ? (w - ax[ps] + dx[ps] - 1) / dx[ps] : w, ph = il ? (h - ay[ps] + dy[ps] - 1) / dy[ps] : h; if (pw <= 0 || ph <= 0) continue;
    int rb = (pw * bpp + 7) / 8; u8 *prev = NULL;
    for (int y = 0; y < ph; y++) { int f = *r++;
      for (int i = 0; i < rb; i++) { int a = i >= bytes ? r[i - bytes] : 0, b = prev ? prev[i] : 0, c = prev && i >= bytes ? prev[i - bytes] : 0, v = 0;
        if (f == 1) v = a; else if (f == 2) v = b; else if (f == 3) v = (a + b) >> 1;
        else if (f == 4) { int q = a + b - c, pa = abs(q - a), pb = abs(q - b), pc = abs(q - c); v = pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
        r[i] += v; }
      u32 *o = out + (il ? (ay[ps] + y * dy[ps]) : y) * w + (il ? ax[ps] : 0); int step = il ? dx[ps] : 1;
      for (int x = 0; x < pw; x++, o += step) { int s[4] = {0}; u32 A = 255;
        if (bd == 8) for (int k = 0; k < ch; k++) s[k] = r[x * ch + k];
        else if (bd == 16) for (int k = 0; k < ch; k++) s[k] = r[(x * ch + k) * 2] << 8 | r[(x * ch + k) * 2 + 1];
        else s[0] = (r[x * bd >> 3] >> (8 - bd - (x * bd & 7))) & ((1 << bd) - 1);
        if (ct == 3) { *o = pal[s[0] & 255]; continue; }
        if (key[0] >= 0 && s[0] == key[0] && (ct == 0 || (s[1] == key[1] && s[2] == key[2]))) A = 0;
        if (bd == 16) for (int k = 0; k < 4; k++) s[k] >>= 8; else if (bd < 8) s[0] = s[0] * 255 / ((1 << bd) - 1);
        if (ct == 4) A = s[1]; if (ct == 6) A = s[3];
        if (ct == 0 || ct == 4) s[1] = s[2] = s[0];
        *o = A << 24 | s[0] << 16 | s[1] << 8 | s[2]; }
      prev = r; r += rb; }
  }
  free(raw); return 0;
}
