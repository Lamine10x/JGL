// Moteur audio : synthe MIDI, tonalites (MMAPI, Nokia OTA) et WAV. Tout est mixe en mono 22050 Hz.
#include "audio.h"
#include <math.h>
#ifdef __3DS__
#include <3ds.h>
static LightLock lk = 1;   // 1 = libre
#define LOCK() LightLock_Lock(&lk)
#define UNLOCK() LightLock_Unlock(&lk)
#else
#define LOCK() ((void)0)
#define UNLOCK() ((void)0)
#endif
#define NS 32
#define NV 24
#define BLK SND_BLK
#define MAXEV 60000
typedef struct { u32 t; u8 st, a, b; } SEv;                 // t en echantillons
typedef struct { u8 prog, vol, expr, sus; s32 bend; } Chan; // bend : facteur 16.16
typedef struct { int id, loops; u32 use, bytes; u8 on, vol; SEv *ev; int nev, iev; u32 pos, dur; Chan ch[16]; s16 *pcm; u32 np, rate, fr; } Snd;
typedef struct { Snd *own; u8 live, ch, key, st, drum, hp; u32 ph, inc, sweep, rng; const s16 *w; s32 env, att, dec, sus, rel, vel, amp; int left; s32 lastn; } Voice;
enum { E_ATT, E_DEC, E_REL };
static Snd snd[NS]; static Voice vo[NV]; static int gen; static u32 useT, totalBytes; int snd_enabled = 1;
static u32 freqInc[128];

// ---------- formes d'onde et instruments
enum { W_SIN, W_TRI, W_SAW, W_SQR, W_ORG, W_PNO, W_BEL, W_PUL, NW };
static s16 wave[NW][256];
typedef struct { u8 w; u16 att; float dec, sus, rel; } Inst; // ms, s, 0..1, s
static const Inst fam[16] = {
  {W_PNO,2,.9f,0,.12f},{W_BEL,1,.7f,0,.25f},{W_ORG,8,1,.85f,.04f},{W_SAW,2,.6f,0,.08f},{W_TRI,3,1.2f,.35f,.06f},{W_SAW,60,1,.8f,.15f},{W_SAW,50,1,.75f,.2f},{W_SAW,20,.4f,.7f,.07f},
  {W_SQR,12,1,.8f,.06f},{W_TRI,25,1,.9f,.08f},{W_SQR,3,1,.75f,.05f},{W_SAW,120,1,.7f,.4f},{W_BEL,40,1.5f,.4f,.4f},{W_PUL,2,.5f,0,.08f},{W_BEL,1,.35f,0,.1f},{W_SIN,10,1,.5f,.2f}};
typedef struct { s32 att, dec, sus, rel; const s16 *w; } IP;
static IP ins[16]; static int ready;
static s32 kdec(float tau) { return (s32)(65536.0 * exp(-(double)BLK / (SND_RATE * tau))); }
static void init(void) {
  if (ready) return; ready = 1;
  for (int w = 0; w < NW; w++) {
    double t[256], mx = 0;
    for (int i = 0; i < 256; i++) {
      double x = i * 6.283185307179586 / 256, v = 0;
      switch (w) {
        case W_SIN: v = sin(x); break;
        case W_TRI: for (int h = 1; h < 10; h += 2) v += ((h >> 1) & 1 ? -1 : 1) * sin(h * x) / (h * h); break;
        case W_SAW: for (int h = 1; h < 11; h++) v += sin(h * x) / h * (1 - h / 14.0); break;
        case W_SQR: for (int h = 1; h < 12; h += 2) v += sin(h * x) / h; break;
        case W_ORG: v = sin(x) + .6 * sin(2 * x) + .4 * sin(3 * x) + .25 * sin(4 * x) + .15 * sin(8 * x); break;
        case W_PNO: v = sin(x) + .55 * sin(2 * x) + .3 * sin(3 * x) + .22 * sin(4 * x) + .1 * sin(5 * x) + .07 * sin(6 * x); break;
        case W_BEL: v = sin(x) + .5 * sin(4 * x) + .2 * sin(9 * x); break;
        case W_PUL: for (int h = 1; h < 12; h++) v += sin(h * 3.14159265 * .25) / h * cos(h * x); break;
      }
      t[i] = v; if (fabs(v) > mx) mx = fabs(v);
    }
    for (int i = 0; i < 256; i++) wave[w][i] = (s16)(t[i] / mx * 32000);
  }
  for (int i = 0; i < 16; i++) { int a = fam[i].att * SND_RATE / 1000 / BLK; ins[i].att = 32767 / (a < 1 ? 1 : a); ins[i].dec = kdec(fam[i].dec); ins[i].sus = (s32)(fam[i].sus * 32767); ins[i].rel = kdec(fam[i].rel); ins[i].w = wave[fam[i].w]; }
  for (int i = 0; i < 128; i++) freqInc[i] = (u32)(440.0 * pow(2, (i - 69) / 12.0) / SND_RATE * 4294967296.0);
}

// ---------- voix
static Voice *grab(void) {
  Voice *b = &vo[0]; s32 bs = 0x7fffffff;
  for (int i = 0; i < NV; i++) { if (!vo[i].live) { b = &vo[i]; break; } s32 s = vo[i].env + (vo[i].st == E_REL ? 0 : 40000); if (s < bs) { bs = s; b = &vo[i]; } }
  memset(b, 0, sizeof *b); b->live = 1; b->rng = 0x12345 + useT * 77; useT++; return b;
}
static void drum(Snd *s, int ch, int key, int vel) {
  Voice *v = grab(); v->own = s; v->ch = ch; v->key = key; v->vel = vel; v->drum = 1; v->left = -1; v->env = 32767; v->st = E_DEC; v->w = wave[W_SIN]; float len, f = 0; int sweep = 65536;
  switch (key) {
    case 35: case 36: f = 130; len = .09f; sweep = 64200; v->vel = vel * 5 / 4; break;
    case 41: case 43: case 45: case 47: case 48: case 50: f = 90.f + (key - 41) * 14; len = .14f; sweep = 65000; break;
    case 37: case 39: case 38: case 40: v->w = NULL; len = .07f; break;
    case 42: case 44: case 54: case 69: case 70: case 82: v->w = NULL; v->hp = 1; len = .025f; break;
    case 46: v->w = NULL; v->hp = 1; len = .12f; break;
    case 49: case 51: case 52: case 53: case 55: case 57: case 59: v->w = NULL; v->hp = 1; len = .3f; break;
    case 60: case 61: case 62: case 63: case 64: case 65: case 66: f = 330.f - (key - 60) * 30; len = .07f; sweep = 65300; break;
    default: f = 800; len = .03f; break;
  }
  v->inc = (u32)(f / SND_RATE * 4294967296.0f); v->sweep = sweep; v->dec = kdec(len); v->rel = v->dec;
}
static u32 bent(int key, s32 bend) { return (u32)((u64)freqInc[key & 127] * bend >> 16); }
static Voice *note(Snd *s, int ch, int key, int vel, int prog, s32 bend) {
  Voice *v = grab(); const IP *p = &ins[prog >> 3 & 15]; v->own = s; v->ch = ch; v->key = key; v->vel = vel; v->att = p->att; v->dec = p->dec; v->sus = p->sus; v->rel = p->rel; v->w = p->w;
  if ((prog >> 3) == 15) { v->w = prog == 121 || prog == 122 || prog == 126 || prog == 127 ? NULL : wave[W_SIN]; }
  if (prog == 81) v->w = wave[W_SAW]; else if (prog == 82) v->w = wave[W_TRI]; else if (prog == 38 || prog == 39) v->w = wave[W_SQR];
  if (key > 88 && v->w) v->w = wave[W_TRI];
  v->inc = bent(key, bend); v->left = -1; return v;
}
static void off(Snd *s, int ch, int key, int hard) { // key -1 : toutes
  for (int i = 0; i < NV; i++) { Voice *v = &vo[i]; if (!v->live || v->own != s || (ch >= 0 && v->ch != ch) || (key >= 0 && v->key != key)) continue; if (hard) { v->st = E_REL; v->rel = 40000; v->own = NULL; } else if (!v->drum) v->st = E_REL; } // own NULL : le volume reste celui du dernier bloc
}
static void chans(Snd *s) { for (int i = 0; i < 16; i++) { s->ch[i].prog = 0; s->ch[i].vol = 100; s->ch[i].expr = 127; s->ch[i].sus = 0; s->ch[i].bend = 65536; } }
static void fire(Snd *s, const SEv *e, int quiet) {
  int c = e->st & 15; Chan *h = &s->ch[c];
  switch (e->st >> 4) {
    case 9: if (e->b) { if (quiet) return; if (c == 9) drum(s, c, e->a, e->b); else note(s, c, e->a, e->b, h->prog, h->bend); return; } // fallthrough : velocite 0 = relache
    case 8: if (!h->sus) off(s, c, e->a, 0); return;
    case 11:
      if (e->a == 7) h->vol = e->b; else if (e->a == 11) h->expr = e->b; else if (e->a == 64) { h->sus = e->b >= 64; if (!h->sus) off(s, c, -1, 0); }
      else if (e->a == 120 || e->a == 123) off(s, c, -1, 0); else if (e->a == 121) { h->expr = 127; h->sus = 0; h->bend = 65536; } return;
    case 12: h->prog = e->a; return;
    case 14: h->bend = (s32)(65536 * powf(2, ((e->a | e->b << 7) - 8192) / 8192.0f / 6)); for (int i = 0; i < NV; i++) if (vo[i].live && vo[i].own == s && vo[i].ch == c && !vo[i].drum) vo[i].inc = bent(vo[i].key, h->bend); return;
  }
}
static void mix_voice(Voice *v, s32 *acc) {
  if (v->left >= 0 && !v->left--) { v->left = -1; v->st = E_REL; }
  switch (v->st) {
    case E_ATT: v->env += v->att; if (v->env >= 32767) { v->env = 32767; v->st = E_DEC; } break;
    case E_DEC: v->env = v->sus + (s32)((s64)(v->env - v->sus) * v->dec >> 16); break;
    default: v->env = (s32)((s64)v->env * v->rel >> 16);
  }
  if (v->env < 60 && v->st != E_ATT) { v->live = 0; return; }
  Snd *s = v->own; s32 g = v->vel * 127; // 0..16129
  if (s) { Chan *c = &s->ch[v->ch & 15]; g = g * c->vol / 127 * c->expr / 127 * s->vol / 100; v->rng ^= 0; v->lastn = g; } else if (v->ch < 16 && v->lastn) g = v->lastn;
  s32 tgt = (s32)((s64)v->env * g >> 14), a = v->amp, da = (tgt - a) / BLK; v->amp = tgt; a <<= 0; u32 ph = v->ph;
  if (v->w) { const s16 *w = v->w; u32 inc = v->inc; for (int i = 0; i < BLK; i++, ph += inc, a += da) acc[i] += w[ph >> 24] * a >> 17; if (v->sweep) v->inc = (u32)((u64)v->inc * v->sweep >> 16); }
  else { u32 r = v->rng; s32 last = (s32)v->sweep; for (int i = 0; i < BLK; i++, a += da) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; s32 n = (s16)r >> 1, x = v->hp ? n - last : n; last = n; acc[i] += x * a >> 17; } v->rng = r; }
  v->ph = ph;
}
static void seq_rewind(Snd *s) { s->pos = 0; s->iev = 0; s->fr = 0; if (s->ev) { off(s, -1, -1, 1); chans(s); } }
static void step(Snd *s, s32 *acc) {
  if (s->ev) {
    u32 end = s->pos + BLK; while (s->iev < s->nev && s->ev[s->iev].t < end) fire(s, &s->ev[s->iev++], 0); s->pos = end;
  } else { // WAV : interpolation la plus simple
    u32 st = (u32)(((u64)s->rate << 16) / SND_RATE); const s16 *p = s->pcm; int vol = s->vol * 200 / 100;
    for (int i = 0; i < BLK && s->pos < s->np; i++) { s32 x = p[s->pos], y = s->pos + 1 < s->np ? p[s->pos + 1] : x; x += (y - x) * (s32)(s->fr >> 4) >> 12; acc[i] += x * vol >> 8; s->fr += st; s->pos += s->fr >> 16; s->fr &= 0xffff; }
  }
  if (s->pos >= s->dur) { if (s->loops < 0 || --s->loops > 0) seq_rewind(s); else { s->on = 0; s->pos = 0; s->iev = 0; if (s->ev) off(s, -1, -1, 0); } }
}
void snd_mix(s16 *out, int n) {
  init();
  for (; n >= BLK; n -= BLK, out += BLK) {
    s32 acc[BLK] = {0}; LOCK();
    for (int i = 0; i < NS; i++) if (snd[i].on) step(&snd[i], acc);
    for (int i = 0; i < NV; i++) if (vo[i].live) mix_voice(&vo[i], acc);
    UNLOCK();
    for (int i = 0; i < BLK; i++) { s32 x = acc[i]; if (x > 24000) x = 24000 + (x - 24000) / 4; if (x < -24000) x = -24000 + (x + 24000) / 4; out[i] = !snd_enabled ? 0 : (s16)(x > 32767 ? 32767 : x < -32768 ? -32768 : x); }
  }
}

// ---------- lecture des formats
static int ev_add(Snd *s, int *cap, double sec, int st, int a, int b) {
  if (s->nev >= MAXEV || sec > 3600) return 0;
  if (s->nev >= *cap) { int c = *cap ? *cap * 2 : 256; SEv *e = realloc(s->ev, c * sizeof(SEv)); if (!e) return 0; s->ev = e; *cap = c; }
  SEv *e = &s->ev[s->nev++]; e->t = (u32)(sec * SND_RATE); e->st = st; e->a = a & 127; e->b = b & 127; return 1;
}
typedef struct { const u8 *p, *e; u32 tick; u8 run, done; } Trk;
static u32 be32(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static u32 vlq(Trk *t) { u32 v = 0; for (int i = 0; i < 4 && t->p < t->e; i++) { u8 c = *t->p++; v = v << 7 | (c & 127); if (!(c & 128)) break; } return v; }
static int load_midi(Snd *s, const u8 *d, u32 n) {
  if (n < 22) return 0; u32 hl = be32(d + 4); if (hl < 6 || hl > n - 8) return 0; int div = d[12] << 8 | d[13], nt = 0, cap = 0; static Trk tr[64]; const u8 *p = d + 8 + hl, *e = d + n;
  double tick = 0, spt; if (div & 0x8000) { int fps = 256 - d[12]; spt = 1.0 / ((fps ? fps : 25) * (d[13] ? d[13] : 40)); } else { if (!div) div = 96; spt = .5 / div; }
  while (e - p >= 8 && nt < 64) { u32 l = be32(p + 4); int ok = !memcmp(p, "MTrk", 4); p += 8; if (l > (u32)(e - p)) l = (u32)(e - p); if (ok) { Trk *t = &tr[nt++]; t->p = p; t->e = p + l; t->run = t->done = 0; t->tick = vlq(t); } p += l; }
  double sec = 0;
  for (;;) {
    Trk *t = NULL; for (int i = 0; i < nt; i++) if (!tr[i].done && (!t || tr[i].tick < t->tick)) t = &tr[i];
    if (!t) break;
    sec += (t->tick - tick) * spt; tick = t->tick;
    if (t->p >= t->e) { t->done = 1; continue; }
    u8 st = *t->p; if (st & 128) t->p++; else st = t->run;
    if (st == 0xff) { if (t->e - t->p < 2) { t->done = 1; continue; } u8 ty = *t->p++; u32 l = vlq(t); if (l > (u32)(t->e - t->p)) { t->done = 1; continue; }
      if (ty == 0x51 && l == 3 && !(div & 0x8000)) spt = (t->p[0] << 16 | t->p[1] << 8 | t->p[2]) / 1e6 / div; t->p += l; if (ty == 0x2f) { t->done = 1; continue; } }
    else if (st >= 0xf0) { u32 l = vlq(t); if (l > (u32)(t->e - t->p)) { t->done = 1; continue; } t->p += l; }
    else if (st >= 0x80) { t->run = st; int two = (st >> 4) != 12 && (st >> 4) != 13; if (t->e - t->p < 1 + two) { t->done = 1; continue; } u8 a = *t->p++, b = two ? *t->p++ : 0, k = st >> 4;
      if (k == 8 || k == 9 || k == 12 || k == 14 || (k == 11 && (a == 7 || a == 11 || a == 64 || a >= 120))) if (!ev_add(s, &cap, sec, st, a, b)) break; }
    else { t->done = 1; continue; }
    t->tick += vlq(t);
  }
  s->dur = (u32)((sec + .05) * SND_RATE); return s->nev > 0;
}
static int load_wav(Snd *s, const u8 *d, u32 n) {
  const u8 *f = NULL, *x = NULL; u32 xl = 0; for (u32 p = 12; p + 8 <= n;) { u32 l = d[p + 4] | d[p + 5] << 8 | d[p + 6] << 16 | (u32)d[p + 7] << 24; if (l > n - p - 8) l = n - p - 8; if (!memcmp(d + p, "fmt ", 4) && l >= 16) f = d + p + 8; else if (!memcmp(d + p, "data", 4)) { x = d + p + 8; xl = l; } p += 8 + l + (l & 1); }
  if (!f || !x) return 0; int fmt = f[0] | f[1] << 8, nc = f[2], bits = f[14], ba = f[12] | f[13] << 8; s->rate = f[4] | f[5] << 8 | f[6] << 16; u32 np;
  if (nc < 1 || nc > 2 || s->rate < 1000 || s->rate > 96000) return 0;
  if (fmt == 0x11) { if (ba < 4 * nc + 4 || ba > 8192) return 0; np = (xl + ba - 1) / ba * ((ba / nc - 4) * 2 + 1); } else if (fmt == 1 && (bits == 8 || bits == 16)) np = xl / (nc * bits / 8); else if ((fmt == 6 || fmt == 7) && bits == 8) np = xl / nc; else return 0;
  if (np > 1500000) np = 1500000; if (!np) return 0; s16 *o = s->pcm = malloc(np * 2); if (!o) return 0; u32 k = 0;
  if (fmt == 1 && bits == 8) for (; k < np; k++) { int v = x[k * nc] - 128; if (nc == 2) v = (v + x[k * 2 + 1] - 128) / 2; o[k] = v * 256; }
  else if (fmt == 1) for (; k < np; k++) { const u8 *q = x + k * nc * 2; int v = (s16)(q[0] | q[1] << 8); if (nc == 2) v = (v + (s16)(q[2] | q[3] << 8)) / 2; o[k] = v; }
  else if (fmt == 7) for (; k < np; k++) { u8 u = ~x[k * nc]; int v = (((u & 15) << 3) + 132) << (u >> 4 & 7); v -= 132; o[k] = u & 128 ? -v : v; }
  else if (fmt == 6) for (; k < np; k++) { u8 u = x[k * nc] ^ 0x55; int g = u >> 4 & 7, v = (u & 15) << 4; v = g ? (v + 0x108) << (g - 1) : v + 8; o[k] = u & 128 ? v : -v; }
  else { // IMA ADPCM, voie de gauche
    static const s8 ix[16] = {-1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8}; static s16 st[89]; if (!st[0]) { double v = 7; static const s16 first[] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767}; (void)v; memcpy(st, first, sizeof st); }
    for (u32 b = 0; b + 4 * nc <= xl && k < np; b += ba) { const u8 *q = x + b; int pr = (s16)(q[0] | q[1] << 8), i = q[2] > 88 ? 88 : q[2]; o[k++] = pr; u32 lim = xl - b < (u32)ba ? xl - b : ba;
      for (u32 c = 4 * nc; c < lim && k < np; c++) { if (nc == 2 && ((c - 8) >> 2 & 1)) continue; for (int h = 0; h < 2 && k < np; h++) { int z = h ? q[c] >> 4 : q[c] & 15, stp = st[i], df = stp >> 3; if (z & 1) df += stp >> 2; if (z & 2) df += stp >> 1; if (z & 4) df += stp; pr += z & 8 ? -df : df; pr = pr > 32767 ? 32767 : pr < -32768 ? -32768 : pr; i += ix[z]; i = i < 0 ? 0 : i > 88 ? 88 : i; o[k++] = pr; } } }
  }
  s->np = k; s->dur = k; return k > 0;
}
// tonalites
typedef struct { Snd *s; int cap, vol; double t, unit; } Tone;
static int tone_note(Tone *o, int key, double len) { if (key >= 0 && key < 128 && o->vol > 0) { if (!ev_add(o->s, &o->cap, o->t, 0x90, key, o->vol) || !ev_add(o->s, &o->cap, o->t + len * .95, 0x80, key, 0)) return 0; } o->t += len; return 1; }
static int tone_run(Tone *o, const s8 *d, int n, int i, int end, int depth) { // sequence MMAPI : joue [i, end[
  int tempo = 120, res = 64, rep = 1; if (depth > 8) return 0;
  (void)tempo; (void)res;
  for (; i + 1 < end; i += 2) {
    int a = d[i], b = d[i + 1];
    if (a == -5) { while (i < end && !(d[i] == -6 && d[i + 1] == b)) i += 2; continue; }
    if (a == -6) return 1;
    if (a == -7) { for (int j = 0; j + 1 < n; j += 2) if (d[j] == -5 && d[j + 1] == b) { if (!tone_run(o, d, n, j + 2, n & ~1, depth + 1)) return 0; break; } continue; }
    if (a == -8) { o->vol = b * 127 / 100; continue; }
    if (a == -9) { rep = b < 1 ? 1 : b; continue; }
    if (a < -1) continue;
    if (b < 1) return 0; for (; rep > 0; rep--) if (!tone_note(o, a, b * o->unit)) return 0; rep = 1;
  }
  return 1;
}
static int load_tone(Snd *s, const u8 *d, u32 n) {
  Tone o = {s, 0, 100, 0, 0}; const s8 *q = (const s8*)d; int tempo = 120, res = 64; u32 i = 0;
  for (; i + 1 < n; i += 2) { if (q[i] == -3) tempo = q[i + 1] * 4; else if (q[i] == -4) res = q[i + 1]; else if (q[i] != -2) break; }
  if (tempo < 20 || res < 1) return 0; o.unit = 240.0 / (res * tempo); ev_add(s, &o.cap, 0, 0xc0, 80, 0); tone_run(&o, q, (int)n, (int)i, (int)(n & ~1u), 0);
  s->dur = (u32)(o.t * SND_RATE) + 1; return s->nev > 1;
}
typedef struct { const u8 *d; u32 n, p; } BR;
static int br(BR *b, int k) { int v = 0; while (k--) { v = v << 1 | (b->p < b->n * 8 ? b->d[b->p >> 3] >> (7 - (b->p & 7)) & 1 : 0); b->p++; } return v; }
static int load_ota(Snd *s, const u8 *d, u32 n) { // sonnerie Nokia (Smart Messaging)
  static const u16 bpm[32] = {25,28,31,35,40,45,50,56,63,70,80,90,100,112,125,140,160,180,200,225,250,285,320,355,400,450,500,565,635,715,800,900};
  BR b = {d, n, 0}; Tone o = {s, 0, 100, 0, 0}; int nc = br(&b, 8), found = 0; for (int i = 0; i < nc && i < 4 && !found; i++) { if (b.p & 7) b.p += 8 - (b.p & 7); int c = br(&b, 7); if (c == 0x1d) found = 1; else if (c == 0x22) br(&b, 1); } // 0x25 sonnerie, 0x1d son, 0x22 unicode
  if (!found) return 0; int ty = br(&b, 3); if (ty == 1) { int l = br(&b, 4); br(&b, l * 8); } else if (ty != 2) return 0;
  int np = br(&b, 8), oct = 1, tp = 8; u32 pos[4] = {0}; int cnt[4] = {0}; ev_add(s, &o.cap, 0, 0xc0, 80, 0);
  while (np-- > 0 && b.p < n * 8) {
    if (br(&b, 3)) break; int id = br(&b, 2), loop = br(&b, 4), len = br(&b, 8); if (len) { pos[id] = b.p; cnt[id] = len; } else len = cnt[id]; if (loop == 15) loop = 0; u32 after = b.p, e = 0;
    for (int r = 0; r <= loop; r++) { b.p = pos[id]; if (!pos[id]) break;
      for (int k = 0; k < len && b.p < n * 8; k++) switch (br(&b, 3)) {
        case 1: { int nt = br(&b, 4), du = br(&b, 3), sp = br(&b, 2); double l = 240.0 / bpm[tp] / (1 << (du > 5 ? 5 : du)); if (sp == 1) l *= 1.5; else if (sp == 2) l *= 1.75; else if (sp == 3) l *= 2 / 3.0; if (!tone_note(&o, nt ? 59 + nt + 12 * oct : -1, l)) return s->nev > 1; break; }
        case 2: oct = br(&b, 2); break; case 3: br(&b, 2); break; case 4: tp = br(&b, 5); break; case 5: o.vol = br(&b, 4) * 8; break; default: np = 0; k = len; }
      e = b.p; }
    b.p = cnt[id] && pos[id] < after ? (pos[id] == after ? e : after) : e; if (pos[id] == after) b.p = e;
  }
  s->dur = (u32)(o.t * SND_RATE) + 1; return s->nev > 1;
}

// ---------- interface
static Snd *find(int id) { Snd *s = &snd[id & (NS - 1)]; return id > 0 && s->id == id ? s : NULL; }
static void drop(Snd *s) { off(s, -1, -1, 1); for (int i = 0; i < NV; i++) if (vo[i].own == s) vo[i].own = NULL; totalBytes -= s->bytes; free(s->ev); free(s->pcm); memset(s, 0, sizeof *s); }
static Snd *oldest(void) { Snd *b = NULL; for (int i = 0; i < NS; i++) if (snd[i].id && !snd[i].on && (!b || snd[i].use < b->use)) b = &snd[i]; return b; }
int snd_new(const u8 *d, u32 n, int kind) {
  init(); Snd t; memset(&t, 0, sizeof t); int ok = 0;
  if (kind == 1) ok = load_tone(&t, d, n); else if (n > 14 && !memcmp(d, "MThd", 4)) ok = load_midi(&t, d, n); else if (n > 44 && !memcmp(d, "RIFF", 4)) { ok = load_wav(&t, d, n); if (!ok && n > 60 && !memcmp(d + 8, "RMID", 4)) ok = load_midi(&t, d + 20, n - 20); }
  else if (n > 2 && d[0] == 0xfe) ok = load_tone(&t, d, n); else if (n > 4 && d[0] <= 4 && d[0] && (d[1] >> 1 == 0x25 || d[1] >> 1 == 0x1d)) ok = load_ota(&t, d, n);
  if (!ok) { free(t.ev); free(t.pcm); return 0; }
  t.bytes = t.np * 2 + t.nev * (u32)sizeof(SEv); t.vol = 100; chans(&t); LOCK();
  Snd *s = NULL, *v; while (totalBytes + t.bytes > 5u << 20 && (v = oldest())) drop(v);
  for (int i = 0; i < NS && !s; i++) if (!snd[i].id) s = &snd[i];
  if (!s && (s = oldest())) drop(s);
  if (s) { t.id = (gen = (gen + 1) & 0xffffff) << 5 | (int)(s - snd); t.use = useT++; *s = t; totalBytes += t.bytes; }
  UNLOCK(); if (!s) { free(t.ev); free(t.pcm); return 0; } return t.id;
}
int snd_play(int id, int loops) { LOCK(); Snd *s = find(id); if (s) { s->loops = loops; s->on = 1; s->use = useT++; } UNLOCK(); return s != NULL; }
void snd_stop(int id) { LOCK(); Snd *s = find(id); if (s && s->on) { s->on = 0; off(s, -1, -1, 0); } UNLOCK(); }
int snd_playing(int id) { Snd *s = find(id); return s ? s->on : -1; }
void snd_free(int id) { LOCK(); Snd *s = find(id); if (s) drop(s); UNLOCK(); }
void snd_vol(int id, int v) { Snd *s = find(id); if (s) s->vol = v < 0 ? 0 : v > 100 ? 100 : v; }
int snd_ms(int id, int dur) { Snd *s = find(id); return s ? (int)((u64)(dur ? s->dur : s->pos) * 1000 / (s->ev ? SND_RATE : s->rate)) : -1; }
void snd_seek(int id, int ms) {
  LOCK(); Snd *s = find(id); if (s) { seq_rewind(s); u32 p = (u32)((u64)(ms < 0 ? 0 : ms) * (s->ev ? SND_RATE : s->rate) / 1000); if (p > s->dur) p = s->dur; if (s->ev) while (s->iev < s->nev && s->ev[s->iev].t < p) fire(s, &s->ev[s->iev++], 1); s->pos = p; } UNLOCK();
}
void snd_tone(int key, int ms, int vol) { init(); if (key < 0 || key > 127 || ms <= 0) return; LOCK(); Voice *v = note(NULL, 0, key, vol * 127 / 100, 80, 65536); v->left = (int)((s64)ms * SND_RATE / 1000 / BLK) + 1; UNLOCK(); }
void snd_reset(void) { LOCK(); for (int i = 0; i < NS; i++) if (snd[i].id) drop(&snd[i]); memset(vo, 0, sizeof vo); totalBytes = 0; UNLOCK(); }
