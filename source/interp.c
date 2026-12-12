// Interpreteur de bytecode. Les instructions resolues sont reecrites sur place (opcodes >= 203).
#include "vm.h"
#include "vm_int.h"
#include <math.h>

static s32 d2i(double f) { if (f != f) return 0; if (f >= 2147483647.) return 0x7fffffff; if (f <= -2147483648.) return (s32)0x80000000; return (s32)f; }
static s64 d2l(double f) { if (f != f) return 0; if (f >= 9223372036854775807.) return INT64_MAX; if (f <= -9223372036854775808.) return INT64_MIN; return (s64)f; }
typedef struct { Class *k; Method *m, *r; } ICache; static ICache icache[512];
void loops_reset(void);
void interp_reset(void) { memset(icache, 0, sizeof icache); loops_reset(); }
static Arr *multi(Class *k, u32 *dims, int n) {
  Arr *a = arr_of(k, (s32)dims[0]); if (!a || n < 2) return a;
  for (int i = 0; i < (s32)dims[0]; i++) { Arr *e = multi(k->elem, dims + 1, n - 1); if (!e) return NULL; ((Arr**)ADATA(a))[i] = e; }
  return a;
}
#define S16(p) ((s16)((p)[0] << 8 | (p)[1]))
#define U16(p) ((u16)((p)[0] << 8 | (p)[1]))
#define S32(p) ((s32)((u32)(p)[0] << 24 | (u32)(p)[1] << 16 | (u32)(p)[2] << 8 | (p)[3]))
static __inline s64 gl(u32 *p) { s64 v; memcpy(&v, p, 8); return v; }
static __inline void pl(u32 *p, s64 v) { memcpy(p, &v, 8); }
static __inline double gd(u32 *p) { double v; memcpy(&v, p, 8); return v; }
static __inline void pd(u32 *p, double v) { memcpy(p, &v, 8); }
static __inline float gf(u32 *p) { float v; memcpy(&v, p, 4); return v; }
static __inline void pf(u32 *p, float v) { memcpy(p, &v, 4); }
enum { Q_GET1 = 203, Q_GET2, Q_PUT1, Q_PUT2, Q_SGET1, Q_SGET2, Q_SPUT1, Q_SPUT2, Q_VIRT, Q_SPEC, Q_STAT, Q_NEW,
  // suites d'instructions frequentes executees d'un coup (F_) : seul le 1er octet change, un saut au milieu reste valable
  F_LL, F_LINC, F_INCL, F_INCGOTO, F_LAST, F_LADD, F_LALD, F_LBALD, F_LEQ, F_LNE, F_LLT, F_LGE, F_LGT, F_LLE, F_LIFLT, F_LIFEQ, F_SIPAND, F_BALAND, F_SIPMUL, F_BIPADD, F_ALST, F_ALAST, F_ADDST, F_ADDALD, F_1ADD, F_1SUB, F_L3INC, F_INCLAST, F_A0GET, F_A1GET, F_SGETL, F_LCGE, F_LCLT, F_ANDEQ, F_ANDNE, F_STGOTO, F_0SALD, F_ASTGOTO, F_LOOP };
static const struct { u8 op; s16 a, b, c; } fus[] = { // plus longues d'abord
  {F_INCLAST, 132, 21, 79}, {F_BALAND, 51, 17, 126}, {F_LL, 21, 21, -1}, {F_LINC, 21, 132, -1}, {F_LAST, 21, 79, -1}, {F_LADD, 21, 96, -1}, {F_LALD, 21, 46, -1}, {F_LBALD, 21, 51, -1},
  {F_LEQ, 21, 159, -1}, {F_LNE, 21, 160, -1}, {F_LLT, 21, 161, -1}, {F_LGE, 21, 162, -1}, {F_LGT, 21, 163, -1}, {F_LLE, 21, 164, -1}, {F_LIFLT, 21, 155, -1}, {F_LIFEQ, 21, 153, -1},
  {F_INCL, 132, 21, -1}, {F_INCGOTO, 132, 167, -1}, {F_SIPAND, 17, 126, -1}, {F_SIPMUL, 17, 104, -1}, {F_BIPADD, 16, 96, -1}, {F_ALST, 46, 54, -1}, {F_ALAST, 46, 79, -1}, {F_ADDST, 96, 54, -1}, {F_ADDALD, 96, 46, -1},
  {F_1ADD, 4, 96, -1}, {F_1SUB, 4, 100, -1}, {F_L3INC, 45, 132, -1}, {F_A0GET, 42, 180, -1}, {F_A1GET, 43, 180, -1}, {F_LCGE, 148, 156, -1}, {F_LCLT, 148, 155, -1}, {F_ANDEQ, 126, 153, -1}, {F_ANDNE, 126, 154, -1},
  {F_STGOTO, 54, 167, -1}, {F_0SALD, 42, 53, -1}, {F_ASTGOTO, 79, 167, -1}};
static int op_len(const u8 *code, u32 p) {
  int o = code[p]; const u8 *q = code + ((p + 4) & ~3u);
  if (o == 170) return (int)(q - code - p) + 12 + 4 * (S32(q + 8) - S32(q + 4) + 1);
  if (o == 171) return (int)(q - code - p) + 8 + 8 * S32(q + 4);
  if (o == 196) return code[p + 1] == 132 ? 6 : 4;
  if (o == 185 || o == 200 || o == 201) return 5; if (o == 197) return 4;
  if (o == 16 || o == 18 || (o >= 21 && o <= 25) || (o >= 54 && o <= 58) || o == 169 || o == 188) return 2;
  if (o == 17 || o == 19 || o == 20 || o == 132 || (o >= 153 && o <= 168) || (o >= 178 && o <= 184) || o == 187 || o == 189 || o == 192 || o == 193 || o == 198 || o == 199) return 3;
  return 1;
}
// ---------- boucles connues des jeux (palettes, images retournees ou doublees) : executees en C
// f=champ de l'objet, j=saut interne, n=test interne
// l=charge local, s=range local, i=ajoute au local, g=champ statique, c=constante, k=constante relevee, b=saut, o=autre, z=retour au debut
enum { LP_PAL, LP_RUN, LP_RUN2, LP_ROT, LP_FLIP, LP_APAL, LP_DBL, LP_DBL2, LP_COPY, LP_RUN3, LP_PAL2, LP_RLE };
static const char *const loopT[] = {
  "i0-1 l0 b155 g0 l1 i1+1 l2 l3 l4 i4+1 o51 c255 o126 o46 o79 z",
  "l0 i0-1 b155 g0 l1 i1+1 l2 o79 z",
  "l0 i0-1 b158 g0 l1 i1+1 l2 o79 z",
  "i0-1 l0 b155 l1 i2-1 l2 l3 l4 o46 o79 l4 l5 o96 s4 z",
  "i0-1 l0 b155 l1 i2-1 l2 l3 l4 i4+1 o46 o79 z",
  "i0-1 l0 b155 g0 l1 i1+1 l3 l4 i4+1 o51 c255 o126 c24 o120 l2 l3 l4 i4+1 o51 c255 o126 o46 c16777215 o126 o128 o79 z",
  "l0 l1 k0 o96 b162 g0 l2 k1 o104 l0 o96 o46 s3 g1 l4 i4+1 l3 o79 g1 l4 i4+1 l3 o79 i0+1 z",
  "l0 l1 c1 o100 b162 g0 l0 g1 l2 o46 o96 o46 s3 g2 l0 c1 o120 g3 l2 c1 o120 o46 o96 l3 o79 g2 l0 c1 o120 c1 o96 g3 l2 c1 o120 o46 o96 l3 o79 g2 l0 c1 o120 g3 l2 c1 o120 c1 o96 o46 o96 l3 o79 g2 l0 c1 o120 c1 o96 g3 l2 c1 o120 c1 o96 o46 o96 l3 o79 i0+1 z",
  "l0 l1 b162 l2 l3 i3+1 l2 l0 o46 o79 i0+1 z",
  "l0 o89 c1 o100 s0 b158 g0 l1 i1+1 l2 o79 z",
  "l0 o89 c1 o100 s0 b158 g0 l1 i1+1 l2 l3 l4 i4+1 o51 c255 o126 o46 o79 z",
  "l0 l1 b162 l2 l3 i3+1 o51 c255 o126 s4 l5 l4 l7 f0 o126 o46 s6 l4 l7 f1 o122 s4 l4 i4-1 n155 g0 l0 i0+1 l6 o79 j167 z"};
typedef struct { u8 *pc; u8 type, op, idx, len; u8 L[8], O[2]; u16 F[4]; s32 K[2]; } Loop; static Loop loops[256]; static int nloops;
void loops_reset(void) { memset(loops, 0, sizeof loops); nloops = 0; }
static Loop *loop_of(u8 *pc) { u32 i = (W(pc) * 2654435761u) >> 24; while (loops[i].pc && loops[i].pc != pc) i = (i + 1) & 255; return &loops[i]; }
static int loop_match(Class *c, u8 *code, u32 n, u32 head, u32 end, const char *t, Loop *r) {
  int lo[8], fo[4], ko[2]; memset(lo, -1, sizeof lo); memset(fo, -1, sizeof fo); ko[0] = ko[1] = -1;
  for (u32 p = head;; t++) {
    if (p > end) return 0; int o = code[p], ln = op_len(code, p), kd = *t++; char *e; s32 a = kd == 'z' ? 0 : (s32)strtol(t, &e, 10); const u8 *q = code + p;
    if (kd == 'l' || kd == 's') {
      int b = kd == 'l' ? 21 : 54, x; if (o >= b && o < b + 5) x = q[1]; else if (o >= b + 5 && o < b + 25) x = (o - b - 5) & 3; else return 0;
      if (lo[a] < 0) lo[a] = x; else if (lo[a] != x) return 0;
    } else if (kd == 'i') { int x = *e == '-' ? -1 : 1; e += 2; if (o != 132 || (s8)q[2] != x) return 0; if (lo[a] < 0) lo[a] = q[1]; else if (lo[a] != q[1]) return 0; }
    else if (kd == 'g') { int x = U16(q + 1); if (o != 178) return 0; if (fo[a] < 0) fo[a] = x; else if (fo[a] != x) return 0; }
    else if (kd == 'c' || kd == 'k') {
      s32 x; if (o >= 2 && o <= 8) x = o - 3; else if (o == 16) x = (s8)q[1]; else if (o == 17) x = S16(q + 1); else if (o == 18 || o == 19) { int y = o == 18 ? q[1] : U16(q + 1); if (c->tag[y] != 3) return 0; x = (s32)c->cp[y]; } else return 0;
      if (kd == 'c') { if (x != a) return 0; } else if (ko[a]++ < 0) r->K[a] = x; else return 0;
    } else if (kd == 'b') { if (o != a) return 0; u32 d = p + S16(q + 1); if (d >= head && d <= end) return 0; }
    else if (kd == 'f') { if (o != 180 || p - head > 255) return 0; r->O[a] = (u8)(p - head); }
    else if (kd == 'j' || kd == 'n') { if (o != a) return 0; }
    else if (kd == 'z') { if (p != end) return 0; break; }
    else if (o != a) return 0;
    p += ln; t = e; if (*t != ' ') return 0;
  }
  for (int i = 0; i < 8; i++) r->L[i] = lo[i] < 0 ? 0 : (u8)lo[i]; for (int i = 0; i < 4; i++) r->F[i] = fo[i] < 0 ? 0 : (u16)fo[i];
  int o = code[head]; r->op = o == 132 ? 132 : 21; r->idx = o == 132 || o <= 25 ? code[head + 1] : (o - 26) & 3; r->len = (u8)op_len(code, head); return 1;
}
static void loops_find(Class *c, u8 *code, u32 n) {
  for (u32 p = 0; p < n;) {
    int l = op_len(code, p); if (l < 1 || p + l > n) return;
    int d = code[p] == 167 ? S16(code + p + 1) : 0;
    if (d < -8 && d > -220 && (u32)-d <= p) for (size_t i = 0; i < sizeof loopT / sizeof *loopT && nloops < 200; i++) {
      Loop r; memset(&r, 0, sizeof r); if (!loop_match(c, code, n, p + d, p, loopT[i], &r)) continue;
      Loop *q = loop_of(code + p + d); if (!q->pc) nloops++; r.pc = code + p + d; r.type = (u8)i; *q = r; break; }
    p += l;
  }
}
static Arr *loop_fld(Class *c, int i) { return c->tag[i] == 109 && ((Field*)P(c->cp[i]))->addr ? (Arr*)P(((Field*)P(c->cp[i]))->addr[0]) : NULL; }
#define V(n) (*(s32*)&loc[r->L[n]])
#define AR(n) ((Arr*)P(loc[r->L[n]]))
#define IN(a, i) ((u32)(i) < (u32)(a)->len)
// fait d'un coup tous les tours sans risque ; la suite (fin de boucle, erreur) est laissee a l'interpreteur
static void loop_run(Loop *r, Class *c, u32 *loc) {
  Arr *a, *b, *d, *e; s32 n, j = 0;
#define LIM(x) { s32 m = (x); if (m < n) n = m; }
  switch (r->type) {
    case LP_PAL: case LP_PAL2: case LP_APAL: {
      a = loop_fld(c, r->F[0]); b = AR(2); d = AR(3); n = V(0); s32 o = V(1), i = V(4); int two = r->type == LP_APAL; if (!a || !b || !d || n <= 0 || o < 0 || i < 0) return;
      LIM(a->len - o) LIM((d->len - i) >> two) u32 *w = (u32*)ADATA(a) + o; const u32 *pl = ADATA(b); const u8 *q = (u8*)ADATA(d) + i; u32 m = (u32)b->len;
      if (two) for (; j < n && q[1] < m; j++, q += 2) *w++ = (u32)q[0] << 24 | (pl[q[1]] & 0xffffff); else for (; j < n && *q < m; j++) *w++ = pl[*q++];
      V(0) -= j; V(1) += j; V(4) += j << two; return; }
    case LP_RUN: case LP_RUN2: case LP_RUN3: {
      a = loop_fld(c, r->F[0]); n = V(0); if (n > 0x7ffffff0) return; if (r->type == LP_RUN) n++; s32 o = V(1); if (!a || n <= 0 || o < 0) return;
      LIM(a->len - o) u32 *w = (u32*)ADATA(a) + o, x = loc[r->L[2]]; for (; j < n; j++) *w++ = x; if (n > 0) { V(0) -= n; V(1) += n; } return; }
    case LP_ROT: case LP_FLIP: {
      a = AR(1); b = AR(3); n = V(0); s32 o = V(2), i = V(4), st = r->type == LP_ROT ? V(5) : 1; if (!a || !b || n <= 0 || o > a->len) return;
      LIM(o) u32 *w = (u32*)ADATA(a) + o; const u32 *q = ADATA(b); for (; j < n && IN(b, i); j++, i += st) *--w = q[i]; V(0) -= j; V(2) -= j; V(4) = i; return; }
    case LP_DBL: {
      a = loop_fld(c, r->F[0]); b = loop_fld(c, r->F[1]); s32 x = V(0); n = V(1) + r->K[0] - x; s64 o = (s64)V(2) * r->K[1] + x; s32 k = V(4); if (!a || !b || n <= 0 || o < 0 || o >= a->len || k < 0) return;
      LIM(a->len - (s32)o) LIM((b->len - k) / 2) if (n <= 0) return; const u32 *q = (u32*)ADATA(a) + o; u32 *w = (u32*)ADATA(b) + k, v = 0; for (; j < n; j++, w += 2) { v = *q++; w[0] = v; w[1] = v; }
      V(0) += n; V(4) += n * 2; loc[r->L[3]] = v; return; }
    case LP_DBL2: {
      a = loop_fld(c, r->F[0]); b = loop_fld(c, r->F[1]); d = loop_fld(c, r->F[2]); e = loop_fld(c, r->F[3]); s32 x = V(0), y = V(2); n = V(1) - 1 - x; if (!a || !b || !d || !e || n <= 0 || x < 0 || y < 0 || y >= 0x10000000 || !IN(b, y) || !IN(e, y * 2 + 1)) return;
      s32 s0 = ((s32*)ADATA(b))[y], r0 = ((s32*)ADATA(e))[y * 2], r1 = ((s32*)ADATA(e))[y * 2 + 1]; if (!IN(a, s0) || !IN(d, r0) || !IN(d, r1)) return;
      LIM(a->len - s0 - x) LIM((d->len - r0) / 2 - x) LIM((d->len - r1) / 2 - x) if (n <= 0) return; const u32 *q = (u32*)ADATA(a) + s0 + x; u32 *w = ADATA(d), *w0 = w + r0 + x * 2, *w1 = w + r1 + x * 2, v = 0;
      for (; j < n; j++, w0 += 2, w1 += 2) { v = *q++; w0[0] = v; w0[1] = v; w1[0] = v; w1[1] = v; } V(0) += n; loc[r->L[3]] = v; return; }
    case LP_RLE: { // images compressees : octet = couleur + nombre de repetitions
      u8 *g0 = r->pc + r->O[0], *g1 = r->pc + r->O[1]; if (*g0 != Q_GET1 || *g1 != Q_GET1 || !loc[r->L[7]]) return; // champs pas encore connus
      u32 *self = SLOTS(P(loc[r->L[7]])), mk = self[U16(g0 + 1)], sh = self[U16(g1 + 1)] & 31, col = loc[r->L[6]]; s32 v = V(4), k = V(0), lim = V(1), x = V(3);
      a = loop_fld(c, r->F[0]); b = AR(2); d = AR(5); if (!a || !b || !d || k < 0 || x < 0) return;
      const u8 *q = ADATA(b); const u32 *pl = ADATA(d); u32 *w = ADATA(a);
      for (; k < lim && x < b->len; x++) { u32 z = q[x], ci = z & mk; s32 m = (s32)(z >> sh); if (!IN(d, ci) || k + m + 1 > a->len) break; col = pl[ci]; for (s32 e2 = k + m + 1; k < e2;) w[k++] = col; v = -2; }
      V(0) = k; V(3) = x; V(4) = v; loc[r->L[6]] = col; return; }
    case LP_COPY: {
      a = AR(2); s32 x = V(0), k = V(3); n = V(1) - x; if (!a || n <= 0 || x < 0 || k < 0) return; LIM(a->len - x) LIM(a->len - k) if (n <= 0) return;
      u32 *w = ADATA(a); for (; j < n; j++) w[k++] = w[x++]; V(0) = x; V(3) = k; return; }
  }
}
#undef V
void interp_fuse(Class *c, u8 *code, u32 n) { // appele au chargement d'une methode
  int nl = nloops; loops_find(c, code, n);
  for (u32 p = 0; p < n;) { // meme code pour les variantes int / float / objet
    int o = code[p], l = op_len(code, p); if (l < 1 || p + l > n) return;
    if (o == 23 || o == 25) o = 21; else if (o >= 26 && o <= 29) o += 16; else if (o >= 34 && o <= 37) o += 8; else if (o == 48 || o == 50) o = 46; else if (o == 56 || o == 58) o = 54; else if (o == 81) o = 79; else if (o == 165 || o == 166) o -= 6;
    code[p] = (u8)o; p += l;
  }
  for (u32 p = 0; p < n;) {
    u32 l = op_len(code, p), p2 = p + l, p3 = p2 < n ? p2 + op_len(code, p2) : n; int o2 = p2 < n ? code[p2] : -2, o3 = p3 < n ? code[p3] : -2;
    for (size_t i = 0; i < sizeof fus / sizeof *fus; i++) if (fus[i].a == code[p] && fus[i].b == o2 && (fus[i].c < 0 || fus[i].c == o3)) { code[p] = fus[i].op; break; }
    p = p2;
  }
  if (nloops != nl) for (int i = 0; i < 256; i++) if (loops[i].pc >= code && loops[i].pc < code + n) *loops[i].pc = F_LOOP;
}

#ifdef __GNUC__ // saut direct d'une instruction a la suivante (plus rapide que le switch)
#define OP(n) case n: L_##n:
#define ANY L_any:
#define NEXT goto *ot[*pc]
#pragma GCC diagnostic ignored "-Woverride-init"
__attribute__((optimize("no-gcse", "no-crossjumping")))
#else
#define OP(n) case n:
#define ANY
#define NEXT break
#endif
void interp(VThread *t) {
#ifdef __GNUC__
  static const void *const optab[256] = {[0 ... 255] = &&L_any, [0] = &&L_0, [1] = &&L_1, [2] = &&L_2, [3] = &&L_3, [4] = &&L_4, [5] = &&L_5, [6] = &&L_6, [7] = &&L_7, [8] = &&L_8, [9] = &&L_9, [10] = &&L_10, [11] = &&L_11, [12] = &&L_12, [13] = &&L_13, [14] = &&L_14, [15] = &&L_15, [16] = &&L_16, [17] = &&L_17, [18] = &&L_18, [19] = &&L_19, [20] = &&L_20, [21] = &&L_21, [23] = &&L_23, [25] = &&L_25, [22] = &&L_22, [24] = &&L_24, [26] = &&L_26, [34] = &&L_34, [42] = &&L_42, [27] = &&L_27, [35] = &&L_35, [43] = &&L_43, [28] = &&L_28, [36] = &&L_36, [44] = &&L_44, [29] = &&L_29, [37] = &&L_37, [45] = &&L_45, [30] = &&L_30, [31] = &&L_31, [32] = &&L_32, [33] = &&L_33, [38] = &&L_38, [39] = &&L_39, [40] = &&L_40, [41] = &&L_41, [46] = &&L_46, [48] = &&L_48, [50] = &&L_50, [47] = &&L_47, [49] = &&L_49, [51] = &&L_51, [52] = &&L_52, [53] = &&L_53, [54] = &&L_54, [56] = &&L_56, [58] = &&L_58, [55] = &&L_55, [57] = &&L_57, [59] = &&L_59, [67] = &&L_67, [75] = &&L_75, [60] = &&L_60, [68] = &&L_68, [76] = &&L_76, [61] = &&L_61, [69] = &&L_69, [77] = &&L_77, [62] = &&L_62, [70] = &&L_70, [78] = &&L_78, [63] = &&L_63, [64] = &&L_64, [65] = &&L_65, [66] = &&L_66, [71] = &&L_71, [72] = &&L_72, [73] = &&L_73, [74] = &&L_74, [79] = &&L_79, [81] = &&L_81, [83] = &&L_83, [80] = &&L_80, [82] = &&L_82, [84] = &&L_84, [85] = &&L_85, [86] = &&L_86, [87] = &&L_87, [88] = &&L_88, [89] = &&L_89, [90] = &&L_90, [91] = &&L_91, [92] = &&L_92, [93] = &&L_93, [94] = &&L_94, [95] = &&L_95, [96] = &&L_96, [97] = &&L_97, [98] = &&L_98, [99] = &&L_99, [100] = &&L_100, [101] = &&L_101, [102] = &&L_102, [103] = &&L_103, [104] = &&L_104, [105] = &&L_105, [106] = &&L_106, [107] = &&L_107, [108] = &&L_108, [109] = &&L_109, [110] = &&L_110, [111] = &&L_111, [112] = &&L_112, [113] = &&L_113, [114] = &&L_114, [115] = &&L_115, [116] = &&L_116, [117] = &&L_117, [118] = &&L_118, [119] = &&L_119, [120] = &&L_120, [122] = &&L_122, [124] = &&L_124, [121] = &&L_121, [123] = &&L_123, [125] = &&L_125, [126] = &&L_126, [127] = &&L_127, [128] = &&L_128, [129] = &&L_129, [130] = &&L_130, [131] = &&L_131, [132] = &&L_132, [133] = &&L_133, [134] = &&L_134, [135] = &&L_135, [136] = &&L_136, [137] = &&L_137, [138] = &&L_138, [139] = &&L_139, [140] = &&L_140, [141] = &&L_141, [142] = &&L_142, [143] = &&L_143, [144] = &&L_144, [145] = &&L_145, [146] = &&L_146, [147] = &&L_147, [148] = &&L_148, [149] = &&L_149, [150] = &&L_150, [151] = &&L_151, [152] = &&L_152, [153] = &&L_153, [154] = &&L_154, [155] = &&L_155, [156] = &&L_156, [157] = &&L_157, [158] = &&L_158, [159] = &&L_159, [165] = &&L_165, [160] = &&L_160, [166] = &&L_166, [161] = &&L_161, [162] = &&L_162, [163] = &&L_163, [164] = &&L_164, [167] = &&L_167, [168] = &&L_168, [169] = &&L_169, [170] = &&L_170, [171] = &&L_171, [172] = &&L_172, [174] = &&L_174, [176] = &&L_176, [173] = &&L_173, [175] = &&L_175, [177] = &&L_177, [178] = &&L_178, [179] = &&L_179, [Q_SGET1] = &&L_Q_SGET1, [Q_SGET2] = &&L_Q_SGET2, [Q_SPUT1] = &&L_Q_SPUT1, [Q_SPUT2] = &&L_Q_SPUT2, [180] = &&L_180, [181] = &&L_181, [Q_GET1] = &&L_Q_GET1, [Q_GET2] = &&L_Q_GET2, [Q_PUT1] = &&L_Q_PUT1, [Q_PUT2] = &&L_Q_PUT2, [182] = &&L_182, [Q_VIRT] = &&L_Q_VIRT, [183] = &&L_183, [Q_SPEC] = &&L_Q_SPEC, [184] = &&L_184, [Q_STAT] = &&L_Q_STAT, [185] = &&L_185, [187] = &&L_187, [Q_NEW] = &&L_Q_NEW, [188] = &&L_188, [189] = &&L_189, [190] = &&L_190, [191] = &&L_191, [192] = &&L_192, [193] = &&L_193, [194] = &&L_194, [195] = &&L_195, [196] = &&L_196, [197] = &&L_197, [198] = &&L_198, [199] = &&L_199, [200] = &&L_200, [201] = &&L_201, [F_LL] = &&L_F_LL, [F_LINC] = &&L_F_LINC, [F_INCL] = &&L_F_INCL, [F_INCGOTO] = &&L_F_INCGOTO, [F_LAST] = &&L_F_LAST, [F_LADD] = &&L_F_LADD, [F_LALD] = &&L_F_LALD, [F_LBALD] = &&L_F_LBALD, [F_LEQ] = &&L_F_LEQ, [F_LNE] = &&L_F_LNE, [F_LLT] = &&L_F_LLT, [F_LGE] = &&L_F_LGE, [F_LGT] = &&L_F_LGT, [F_LLE] = &&L_F_LLE, [F_LIFLT] = &&L_F_LIFLT, [F_LIFEQ] = &&L_F_LIFEQ, [F_SIPAND] = &&L_F_SIPAND, [F_BALAND] = &&L_F_BALAND, [F_SIPMUL] = &&L_F_SIPMUL, [F_BIPADD] = &&L_F_BIPADD, [F_ALST] = &&L_F_ALST, [F_ALAST] = &&L_F_ALAST, [F_ADDST] = &&L_F_ADDST, [F_ADDALD] = &&L_F_ADDALD, [F_1ADD] = &&L_F_1ADD, [F_1SUB] = &&L_F_1SUB, [F_L3INC] = &&L_F_L3INC, [F_INCLAST] = &&L_F_INCLAST, [F_A0GET] = &&L_F_A0GET, [F_A1GET] = &&L_F_A1GET, [F_SGETL] = &&L_F_SGETL, [F_LCGE] = &&L_F_LCGE, [F_LCLT] = &&L_F_LCLT, [F_ANDEQ] = &&L_F_ANDEQ, [F_ANDNE] = &&L_F_ANDNE, [F_STGOTO] = &&L_F_STGOTO, [F_0SALD] = &&L_F_0SALD, [F_ASTGOTO] = &&L_F_ASTGOTO, [F_LOOP] = &&L_F_LOOP};
#endif
#ifdef __GNUC__
  const void *const *ot = optab; __asm__("" : "+r"(ot)); // garde dans un registre
#endif
  Frame *f; Method *m, *mth; Class *c, *k; u8 *pc; u32 *sp, *loc, v; int ilen; s32 i; Obj *o; Arr *a; Field *fd;
  cur = t; budget = t->ev ? 12000 : 4000;
#define LOAD() do { f = t->f; m = f->m; c = m->cls; pc = f->pc; sp = f->sp; loc = f->loc; } while (0)
#define SAVE() do { f->pc = pc; f->sp = sp; } while (0)
#define THROW(x, msg) do { SAVE(); vm_throw("java/lang/" x, msg); goto exc; } while (0)
#define CHK(x) if (!(x)) goto npe
#define NX(n) pc += (n); NEXT
#define BR(cond) if (cond) { i = S16(pc + 1); pc += i; if (i < 0 && --budget <= 0) { SAVE(); return; } } else pc += 3; NEXT
#define YIELDCHK() if (budget <= 0 || t->state != TS_RUN) { SAVE(); return; }
#define INIT(k) if ((k)->state != CS_INITED && start_init(t, k)) { if (t->exc) goto exc; if (t->state != TS_RUN) return; LOAD(); break; }
  LOAD();
  if (t->exc) goto exc;
  for (;;) switch (*pc) {
    OP(0) NX(1);
    OP(1) *sp++ = 0; NX(1);
    OP(2) OP(3) OP(4) OP(5) OP(6) OP(7) OP(8) *sp++ = (u32)(*pc - 3); NX(1);
    OP(9) OP(10) pl(sp, *pc - 9); sp += 2; NX(1);
    OP(11) OP(12) OP(13) pf(sp++, (float)(*pc - 11)); NX(1);
    OP(14) OP(15) pd(sp, *pc - 14); sp += 2; NX(1);
    OP(16) *sp++ = (u32)(s32)(s8)pc[1]; NX(2);
    OP(17) *sp++ = (u32)(s32)S16(pc + 1); NX(3);
    OP(18) OP(19) {
      int x = *pc == 18 ? pc[1] : U16(pc + 1);
      if (c->tag[x] == 8) { SAVE(); JString *s = literal(UTF(c->cp[x])); if (!s) goto exc; c->cp[x] = W(s); c->tag[x] = 108; *sp++ = W(s); }
      else if (c->tag[x] == 7 || c->tag[x] == 107) { SAVE(); k = res_class(c, x); if (!k) goto exc; *sp++ = W(class_obj(k)); }
      else *sp++ = c->cp[x];
      pc += *pc == 18 ? 2 : 3; NEXT; }
    OP(20) i = U16(pc + 1); sp[0] = c->cp[i]; sp[1] = c->cp[i + 1]; sp += 2; NX(3);
    OP(21) OP(23) OP(25) *sp++ = loc[pc[1]]; NX(2);
    OP(22) OP(24) sp[0] = loc[pc[1]]; sp[1] = loc[pc[1] + 1]; sp += 2; NX(2);
    OP(26) OP(34) OP(42) *sp++ = loc[0]; NX(1);
    OP(27) OP(35) OP(43) *sp++ = loc[1]; NX(1);
    OP(28) OP(36) OP(44) *sp++ = loc[2]; NX(1);
    OP(29) OP(37) OP(45) *sp++ = loc[3]; NX(1);
    OP(30) OP(31) OP(32) OP(33) i = *pc - 30; goto l2;
    OP(38) OP(39) OP(40) OP(41) i = *pc - 38;
    l2: sp[0] = loc[i]; sp[1] = loc[i + 1]; sp += 2; NX(1);
#define ALD(T, body) sp -= 2; a = P(sp[0]); i = (s32)sp[1]; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; { T *d = ADATA(a); body; } NX(1)
    OP(46) OP(48) OP(50) ALD(u32, *sp++ = d[i]);
    OP(47) OP(49) ALD(u32, sp[0] = d[i * 2]; sp[1] = d[i * 2 + 1]; sp += 2);
    OP(51) ALD(s8, *sp++ = (u32)(s32)d[i]);
    OP(52) ALD(u16, *sp++ = d[i]);
    OP(53) ALD(s16, *sp++ = (u32)(s32)d[i]);
    OP(54) OP(56) OP(58) loc[pc[1]] = *--sp; NX(2);
    OP(55) OP(57) sp -= 2; loc[pc[1]] = sp[0]; loc[pc[1] + 1] = sp[1]; NX(2);
    OP(59) OP(67) OP(75) loc[0] = *--sp; NX(1);
    OP(60) OP(68) OP(76) loc[1] = *--sp; NX(1);
    OP(61) OP(69) OP(77) loc[2] = *--sp; NX(1);
    OP(62) OP(70) OP(78) loc[3] = *--sp; NX(1);
    OP(63) OP(64) OP(65) OP(66) i = *pc - 63; goto s2;
    OP(71) OP(72) OP(73) OP(74) i = *pc - 71;
    s2: sp -= 2; loc[i] = sp[0]; loc[i + 1] = sp[1]; NX(1);
#define AST(T, n, body) sp -= n; a = P(sp[0]); i = (s32)sp[1]; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; { T *d = ADATA(a); body; } NX(1)
    OP(79) OP(81) AST(u32, 3, d[i] = sp[2]);
    OP(83) AST(u32, 3, o = P(sp[2]); if (o && a->cls->elem != o->cls && !is_sub(o->cls, a->cls->elem)) goto ase; d[i] = sp[2]);
    OP(80) OP(82) AST(u32, 4, d[i * 2] = sp[2]; d[i * 2 + 1] = sp[3]);
    OP(84) AST(u8, 3, d[i] = (u8)sp[2]);
    OP(85) OP(86) AST(u16, 3, d[i] = (u16)sp[2]);
    OP(87) sp--; NX(1);
    OP(88) sp -= 2; NX(1);
    OP(89) sp[0] = sp[-1]; sp++; NX(1);
    OP(90) v = sp[-1]; sp[0] = v; sp[-1] = sp[-2]; sp[-2] = v; sp++; NX(1);
    OP(91) v = sp[-1]; sp[0] = v; sp[-1] = sp[-2]; sp[-2] = sp[-3]; sp[-3] = v; sp++; NX(1);
    OP(92) sp[0] = sp[-2]; sp[1] = sp[-1]; sp += 2; NX(1);
    OP(93) { u32 x = sp[-1], y = sp[-2], z = sp[-3]; sp[-3] = y; sp[-2] = x; sp[-1] = z; sp[0] = y; sp[1] = x; sp += 2; NX(1); }
    OP(94) { u32 x = sp[-1], y = sp[-2], z = sp[-3], w = sp[-4]; sp[-4] = y; sp[-3] = x; sp[-2] = w; sp[-1] = z; sp[0] = y; sp[1] = x; sp += 2; NX(1); }
    OP(95) v = sp[-1]; sp[-1] = sp[-2]; sp[-2] = v; NX(1);
#define BI(e) { u32 y = *--sp, x = sp[-1]; sp[-1] = (u32)(e); } NX(1)
#define BL(e) { sp -= 2; s64 y = gl(sp), x = gl(sp - 2); pl(sp - 2, (s64)(e)); } NX(1)
#define BF(e) { float y = gf(--sp), x = gf(sp - 1); pf(sp - 1, e); } NX(1)
#define BD(e) { sp -= 2; double y = gd(sp), x = gd(sp - 2); pd(sp - 2, e); } NX(1)
    OP(96) BI(x + y);
    OP(97) BL((u64)x + (u64)y);
    OP(98) BF(x + y);
    OP(99) BD(x + y);
    OP(100) BI(x - y);
    OP(101) BL((u64)x - (u64)y);
    OP(102) BF(x - y);
    OP(103) BD(x - y);
    OP(104) BI(x * y);
    OP(105) BL((u64)x * (u64)y);
    OP(106) BF(x * y);
    OP(107) BD(x * y);
    OP(108) if (!sp[-1]) goto arith; BI((s32)y == -1 ? 0u - x : (u32)((s32)x / (s32)y));
    OP(109) if (!gl(sp - 2)) goto arith; BL(y == -1 ? (s64)(0 - (u64)x) : x / y);
    OP(110) BF(x / y);
    OP(111) BD(x / y);
    OP(112) if (!sp[-1]) goto arith; BI((s32)y == -1 ? 0 : (u32)((s32)x % (s32)y));
    OP(113) if (!gl(sp - 2)) goto arith; BL(y == -1 ? 0 : x % y);
    OP(114) BF((float)fmod(x, y));
    OP(115) BD(fmod(x, y));
    OP(116) sp[-1] = 0u - sp[-1]; NX(1);
    OP(117) pl(sp - 2, (s64)(0 - (u64)gl(sp - 2))); NX(1);
    OP(118) OP(119) sp[-1] ^= 0x80000000u; NX(1);
    OP(120) BI(x << (y & 31));
    OP(122) BI((s32)x >> (y & 31));
    OP(124) BI(x >> (y & 31));
#define SHL(e) { int y = (int)(*--sp & 63); s64 x = gl(sp - 2); pl(sp - 2, (s64)(e)); } NX(1)
    OP(121) SHL((u64)x << y);
    OP(123) SHL(x >> y);
    OP(125) SHL((u64)x >> y);
    OP(126) BI(x & y);
    OP(127) BL(x & y);
    OP(128) BI(x | y);
    OP(129) BL(x | y);
    OP(130) BI(x ^ y);
    OP(131) BL(x ^ y);
    OP(132) loc[pc[1]] += (u32)(s32)(s8)pc[2]; NX(3);
    OP(133) pl(sp - 1, (s32)sp[-1]); sp++; NX(1);
    OP(134) pf(sp - 1, (float)(s32)sp[-1]); NX(1);
    OP(135) pd(sp - 1, (s32)sp[-1]); sp++; NX(1);
    OP(136) sp--; NX(1);
    OP(137) pf(sp - 2, (float)gl(sp - 2)); sp--; NX(1);
    OP(138) pd(sp - 2, (double)gl(sp - 2)); NX(1);
    OP(139) sp[-1] = (u32)d2i(gf(sp - 1)); NX(1);
    OP(140) pl(sp - 1, d2l(gf(sp - 1))); sp++; NX(1);
    OP(141) pd(sp - 1, gf(sp - 1)); sp++; NX(1);
    OP(142) sp[-2] = (u32)d2i(gd(sp - 2)); sp--; NX(1);
    OP(143) pl(sp - 2, d2l(gd(sp - 2))); NX(1);
    OP(144) pf(sp - 2, (float)gd(sp - 2)); sp--; NX(1);
    OP(145) sp[-1] = (u32)(s32)(s8)sp[-1]; NX(1);
    OP(146) sp[-1] = (u16)sp[-1]; NX(1);
    OP(147) sp[-1] = (u32)(s32)(s16)sp[-1]; NX(1);
    OP(148) { s64 y = gl(sp - 2), x = gl(sp - 4); sp -= 4; *sp++ = (u32)(x < y ? -1 : x > y); NX(1); }
    OP(149) OP(150) { float y = gf(sp - 1), x = gf(sp - 2); sp -= 2; *sp++ = (u32)(x < y ? -1 : x > y ? 1 : x == y ? 0 : *pc == 149 ? -1 : 1); NX(1); }
    OP(151) OP(152) { double y = gd(sp - 2), x = gd(sp - 4); sp -= 4; *sp++ = (u32)(x < y ? -1 : x > y ? 1 : x == y ? 0 : *pc == 151 ? -1 : 1); NX(1); }
    OP(153) BR((s32)*--sp == 0);
    OP(154) BR((s32)*--sp != 0);
    OP(155) BR((s32)*--sp < 0);
    OP(156) BR((s32)*--sp >= 0);
    OP(157) BR((s32)*--sp > 0);
    OP(158) BR((s32)*--sp <= 0);
#define BR2(op) sp -= 2; BR((s32)sp[0] op (s32)sp[1])
    OP(159) OP(165) BR2(==);
    OP(160) OP(166) BR2(!=);
    OP(161) BR2(<);
    OP(162) BR2(>=);
    OP(163) BR2(>);
    OP(164) BR2(<=);
    OP(167) jump: i = S16(pc + 1); pc += i; if (i < 0 && --budget <= 0) { SAVE(); return; } NEXT;
    OP(168) *sp++ = (u32)(pc - m->code + 3); pc += S16(pc + 1); break;
    OP(169) pc = m->code + loc[pc[1]]; break;
    OP(170) { u8 *q = m->code + (((pc - m->code) + 4) & ~3); i = (s32)*--sp; s32 lo = S32(q + 4), hi = S32(q + 8);
      pc += i < lo || i > hi ? S32(q) : S32(q + 12 + (i - lo) * 4); NEXT; }
    OP(171) { u8 *q = m->code + (((pc - m->code) + 4) & ~3); i = (s32)*--sp; s32 lo = 0, hi = S32(q + 4) - 1, off = S32(q);
      while (lo <= hi) { s32 mid = (lo + hi) >> 1, key = S32(q + 8 + mid * 8); if (key == i) { off = S32(q + 12 + mid * 8); break; } if (key < i) lo = mid + 1; else hi = mid - 1; }
      pc += off; NEXT; }
    OP(172) OP(174) OP(176) OP(173) OP(175) OP(177) {
      // la valeur de retour peut recouvrir le frame (maxLocals = 0) : on lit d'abord le frame
      int cl = m->isClinit, n = m->ret; u32 x = n ? sp[-n] : 0, y = n == 2 ? sp[-1] : 0; Frame *prev = f->prev;
      if (f->lock) mon_exit(t, f->lock);
      if (cl) c->state = CS_INITED;
      sp = loc; t->f = prev; if (!prev) { thread_die(t); return; }
      if (!cl) { if (n) sp[0] = x; if (n == 2) sp[1] = y; prev->sp = sp + n; }
      LOAD(); NEXT; }
    OP(178) OP(179)
      SAVE(); fd = res_field(c, U16(pc + 1)); if (!fd) goto exc;
      if (!fd->addr) THROW("IncompatibleClassChangeError", fd->name);
      k = fd->cls; INIT(k);
      if (*pc == 178) { sp[0] = fd->addr[0]; if (fd->wide) sp[1] = fd->addr[1]; sp += 1 + fd->wide; }
      else { sp -= 1 + fd->wide; fd->addr[0] = sp[0]; if (fd->wide) fd->addr[1] = sp[1]; }
      if (k->state == CS_INITED) { *pc = (u8)((*pc == 178 ? Q_SGET1 : Q_SPUT1) + fd->wide); if (*pc == Q_SGET1 && pc[3] == 21) *pc = F_SGETL; }
      NX(3);
    OP(Q_SGET1) fd = P(c->cp[U16(pc + 1)]); *sp++ = fd->addr[0]; NX(3);
    OP(Q_SGET2) fd = P(c->cp[U16(pc + 1)]); sp[0] = fd->addr[0]; sp[1] = fd->addr[1]; sp += 2; NX(3);
    OP(Q_SPUT1) fd = P(c->cp[U16(pc + 1)]); fd->addr[0] = *--sp; NX(3);
    OP(Q_SPUT2) fd = P(c->cp[U16(pc + 1)]); sp -= 2; fd->addr[0] = sp[0]; fd->addr[1] = sp[1]; NX(3);
    OP(180) OP(181)
      SAVE(); fd = res_field(c, U16(pc + 1)); if (!fd) goto exc;
      if (fd->flags & 8) THROW("IncompatibleClassChangeError", fd->name);
      *pc = (u8)((*pc == 180 ? Q_GET1 : Q_PUT1) + fd->wide); pc[1] = fd->slot >> 8; pc[2] = (u8)fd->slot; break;
    OP(Q_GET1) o = P(sp[-1]); CHK(o); sp[-1] = SLOTS(o)[U16(pc + 1)]; NX(3);
    OP(Q_GET2) o = P(sp[-1]); CHK(o); { u32 *d = SLOTS(o) + U16(pc + 1); sp[-1] = d[0]; *sp++ = d[1]; } NX(3);
    OP(Q_PUT1) o = P(sp[-2]); CHK(o); SLOTS(o)[U16(pc + 1)] = sp[-1]; sp -= 2; NX(3);
    OP(Q_PUT2) o = P(sp[-3]); CHK(o); { u32 *d = SLOTS(o) + U16(pc + 1); d[0] = sp[-2]; d[1] = sp[-1]; } sp -= 3; NX(3);
    OP(182)
      SAVE(); mth = res_method(c, U16(pc + 1)); if (!mth) goto exc;
      if (mth->flags & 8) THROW("IncompatibleClassChangeError", mth->name);
      if (mth->cls->flags & 0x200) { ilen = 3; goto iface; }
      *pc = mth->vt < 0 ? Q_SPEC : Q_VIRT; break;
    OP(Q_VIRT) mth = P(c->cp[U16(pc + 1)]); o = P(sp[-(int)mth->args]); CHK(o); mth = o->cls->vt[mth->vt]; ilen = 3; goto invoke;
    OP(183)
      SAVE(); mth = res_method(c, U16(pc + 1)); if (!mth) goto exc;
      if ((c->flags & 0x20) && mth->name[0] != '<' && !(mth->flags & 2) && mth->cls != c && is_sub(c, mth->cls)) {
        Method *s = lookup(c->super, mth->name, mth->desc); if (s) c->cp[U16(pc + 1)] = W(s); }
      *pc = Q_SPEC; break;
    OP(Q_SPEC) mth = P(c->cp[U16(pc + 1)]); CHK(sp[-(int)mth->args]); ilen = 3; goto invoke;
    OP(184)
      SAVE(); mth = res_method(c, U16(pc + 1)); if (!mth) goto exc;
      if (!(mth->flags & 8)) THROW("IncompatibleClassChangeError", mth->name);
      k = mth->cls; INIT(k);
      if (k->state == CS_INITED) *pc = Q_STAT;
      ilen = 3; goto invoke;
    OP(Q_STAT) mth = P(c->cp[U16(pc + 1)]); ilen = 3; goto invoke;
    OP(185) SAVE(); mth = res_method(c, U16(pc + 1)); if (!mth) goto exc; ilen = 5;
    iface:
      o = P(sp[-(int)mth->args]); CHK(o);
      { ICache *ic = &icache[((W(o->cls) >> 4) ^ (W(mth) >> 3)) & 511];
        if (ic->k == o->cls && ic->m == mth) mth = ic->r;
        else { Method *r = lookup(o->cls, mth->name, mth->desc); if (!r) THROW("AbstractMethodError", mth->name); ic->k = o->cls; ic->m = mth; mth = ic->r = r; } }
    invoke:
      if (mth->native) {
        u32 *args = sp - mth->args; SAVE(); int r = mth->native(args);
        if (t->exc) goto exc;
        if (r == N_OK) { sp = args + mth->ret; pc += ilen; YIELDCHK(); NEXT; }
        if (r == N_RETRY) { if (t->state != TS_RUN) return; LOAD(); budget--; YIELDCHK(); break; }
        f->pc = pc + ilen; LOAD(); break; // N_FRAME : le natif a empile un frame
      }
      if (!mth->code) { SAVE(); vm_throw(mth->flags & 0x100 ? "java/lang/UnsatisfiedLinkError" : "java/lang/AbstractMethodError", mth->name); goto exc; }
      { u32 *nl = sp - mth->args; o = NULL;
        if (mth->flags & 0x20) { SAVE(); o = mth->flags & 8 ? class_obj(mth->cls) : P(nl[0]); if (!mon_enter(t, o)) { t->state = TS_BLOCK; t->wobj = o; return; } }
        f->pc = pc + ilen; f->sp = nl;
        if (!push_frame(t, mth, nl)) { f->pc = pc; if (o) mon_exit(t, o); goto exc; }
        t->f->lock = o; LOAD();
        if (--budget <= 0) return;
        NEXT; }
    OP(187) OP(Q_NEW)
      SAVE(); k = res_class(c, U16(pc + 1)); if (!k) goto exc;
      if (*pc == 187) { if (k->flags & 0x600) THROW("InstantiationError", k->name); INIT(k); if (k->state == CS_INITED) *pc = Q_NEW; }
      o = new_obj(k); if (!o) goto exc;
      *sp++ = W(o); NX(3);
    OP(188) { static const char *nm[] = {"[Z","[C","[F","[D","[B","[S","[I","[J"};
      SAVE(); a = new_arr(nm[(pc[1] - 4) & 7], (s32)sp[-1]); if (!a) goto exc; sp[-1] = W(a); NX(2); }
    OP(189)
      SAVE(); k = res_class(c, U16(pc + 1)); if (!k) goto exc;
      k = arr_class(k); if (!k) goto exc;
      a = arr_of(k, (s32)sp[-1]); if (!a) goto exc;
      sp[-1] = W(a); NX(3);
    OP(190) a = P(sp[-1]); CHK(a); sp[-1] = (u32)a->len; NX(1);
    OP(191) o = P(sp[-1]); CHK(o); SAVE(); t->exc = o; goto exc;
    OP(192) o = P(sp[-1]);
      if (o) { SAVE(); k = res_class(c, U16(pc + 1)); if (!k) goto exc;
        if (o->cls != k && !is_sub(o->cls, k)) { char b[200]; snprintf(b, 200, "%s -> %s", o->cls->name, k->name); THROW("ClassCastException", b); } }
      NX(3);
    OP(193) o = P(sp[-1]); if (o) { SAVE(); k = res_class(c, U16(pc + 1)); if (!k) goto exc; sp[-1] = (u32)is_sub(o->cls, k); } NX(3);
    OP(194) o = P(sp[-1]); CHK(o); if (!mon_enter(t, o)) { SAVE(); t->state = TS_BLOCK; t->wobj = o; return; } sp--; NX(1);
    OP(195) o = P(sp[-1]); CHK(o); sp--; mon_exit(t, o); NX(1);
    OP(196) { int x = U16(pc + 2);
      switch (pc[1]) {
        case 21: case 23: case 25: *sp++ = loc[x]; pc += 4; break;
        case 22: case 24: sp[0] = loc[x]; sp[1] = loc[x + 1]; sp += 2; pc += 4; break;
        case 54: case 56: case 58: loc[x] = *--sp; pc += 4; break;
        case 55: case 57: sp -= 2; loc[x] = sp[0]; loc[x + 1] = sp[1]; pc += 4; break;
        case 132: loc[x] += (u32)(s32)S16(pc + 4); pc += 6; break;
        case 169: pc = m->code + loc[x]; break;
      } break; }
    OP(197) { int n = pc[3]; SAVE(); k = res_class(c, U16(pc + 1)); if (!k) goto exc;
      for (i = 0; i < n; i++) if ((s32)sp[i - n] < 0) THROW("NegativeArraySizeException", NULL);
      a = multi(k, sp - n, n); if (!a) goto exc;
      sp -= n; *sp++ = W(a); NX(4); }
    OP(198) BR(*--sp == 0);
    OP(199) BR(*--sp != 0);
    OP(200) pc += S32(pc + 1); break;
    OP(201) *sp++ = (u32)(pc - m->code + 5); pc += S32(pc + 1); break;
    OP(F_LL) sp[0] = loc[pc[1]]; sp[1] = loc[pc[3]]; sp += 2; NX(4);
    OP(F_LINC) *sp++ = loc[pc[1]]; loc[pc[3]] += (u32)(s32)(s8)pc[4]; NX(5);
    OP(F_INCL) loc[pc[1]] += (u32)(s32)(s8)pc[2]; *sp++ = loc[pc[4]]; NX(5);
    OP(F_L3INC) *sp++ = loc[3]; loc[pc[2]] += (u32)(s32)(s8)pc[3]; NX(4);
    OP(F_INCGOTO) loc[pc[1]] += (u32)(s32)(s8)pc[2]; pc += 3; goto jump;
    OP(F_STGOTO) loc[pc[1]] = *--sp; pc += 2; goto jump;
#define FST(val) { u32 *d = ADATA(a); d[i] = val; }
    OP(F_LAST) sp -= 2; a = P(sp[0]); i = (s32)sp[1]; v = loc[pc[1]]; pc += 2; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; FST(v) NX(1);
    OP(F_INCLAST) loc[pc[1]] += (u32)(s32)(s8)pc[2]; v = loc[pc[4]]; sp -= 2; a = P(sp[0]); i = (s32)sp[1]; pc += 5; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; FST(v) NX(1);
    OP(F_ASTGOTO) sp -= 3; a = P(sp[0]); i = (s32)sp[1]; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; FST(sp[2]) pc += 1; goto jump;
    OP(F_ALAST) sp -= 2; a = P(sp[0]); i = (s32)sp[1]; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; v = ((u32*)ADATA(a))[i];
      sp -= 2; a = P(sp[0]); i = (s32)sp[1]; pc += 1; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; FST(v) NX(1);
    OP(F_LADD) sp[-1] += loc[pc[1]]; NX(3);
#define FLD(T) a = P(sp[-1]); i = (s32)loc[pc[1]]; pc += 2; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; sp[-1] = (u32)(s32)((T*)ADATA(a))[i]; NX(1)
    OP(F_LALD) FLD(s32);
    OP(F_LBALD) FLD(s8);
    OP(F_0SALD) a = P(sp[-1]); i = (s32)loc[0]; pc += 1; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; sp[-1] = (u32)(s32)((s16*)ADATA(a))[i]; NX(1);
    OP(F_ALST) sp -= 2; a = P(sp[0]); i = (s32)sp[1]; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; loc[pc[2]] = ((u32*)ADATA(a))[i]; NX(3);
    OP(F_ADDALD) i = (s32)(sp[-2] + sp[-1]); sp -= 2; a = P(sp[-1]); pc += 1; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; sp[-1] = ((u32*)ADATA(a))[i]; NX(1);
    OP(F_BALAND) sp -= 2; a = P(sp[0]); i = (s32)sp[1]; CHK(a); if ((u32)i >= (u32)a->len) goto aioobe; *sp++ = (u32)(s32)((s8*)ADATA(a))[i] & (u32)(s32)S16(pc + 2); NX(5);
    OP(F_LEQ) v = loc[pc[1]]; pc += 2; sp--; BR((s32)*sp == (s32)v);
    OP(F_LNE) v = loc[pc[1]]; pc += 2; sp--; BR((s32)*sp != (s32)v);
    OP(F_LLT) v = loc[pc[1]]; pc += 2; sp--; BR((s32)*sp < (s32)v);
    OP(F_LGE) v = loc[pc[1]]; pc += 2; sp--; BR((s32)*sp >= (s32)v);
    OP(F_LGT) v = loc[pc[1]]; pc += 2; sp--; BR((s32)*sp > (s32)v);
    OP(F_LLE) v = loc[pc[1]]; pc += 2; sp--; BR((s32)*sp <= (s32)v);
    OP(F_LIFLT) v = loc[pc[1]]; pc += 2; BR((s32)v < 0);
    OP(F_LIFEQ) v = loc[pc[1]]; pc += 2; BR(v == 0);
    OP(F_ANDEQ) sp -= 2; pc += 1; BR(!(sp[0] & sp[1]));
    OP(F_ANDNE) sp -= 2; pc += 1; BR(sp[0] & sp[1]);
    OP(F_LCGE) sp -= 4; pc += 1; BR(gl(sp) >= gl(sp + 2));
    OP(F_LCLT) sp -= 4; pc += 1; BR(gl(sp) < gl(sp + 2));
    OP(F_SIPAND) sp[-1] &= (u32)(s32)S16(pc + 1); NX(4);
    OP(F_SIPMUL) sp[-1] *= (u32)(s32)S16(pc + 1); NX(4);
    OP(F_BIPADD) sp[-1] += (u32)(s32)(s8)pc[1]; NX(3);
    OP(F_ADDST) sp -= 2; loc[pc[2]] = sp[0] + sp[1]; NX(3);
    OP(F_1ADD) sp[-1]++; NX(2);
    OP(F_1SUB) sp[-1]--; NX(2);
#define FGET(n) if (pc[1] != Q_GET1) { *sp++ = loc[n]; NX(1); } o = P(loc[n]); pc += 1; CHK(o); *sp++ = SLOTS(o)[U16(pc + 1)]; NX(3)
    OP(F_A0GET) FGET(0);
    OP(F_A1GET) FGET(1);
    OP(F_SGETL) fd = P(c->cp[U16(pc + 1)]); sp[0] = fd->addr[0]; sp[1] = loc[pc[4]]; sp += 2; NX(5);
    OP(F_LOOP) { Loop *r = loop_of(pc); loop_run(r, c, loc); if (r->op == 132) loc[r->idx] += (u32)(s32)(s8)pc[2]; else *sp++ = loc[r->idx]; NX(r->len); }
    default: ANY jlog("opcode %d inconnu dans %s.%s", *pc, c->name, m->name); THROW("VirtualMachineError", "opcode");
    npe: THROW("NullPointerException", NULL);
    arith: THROW("ArithmeticException", "/ by zero");
    aioobe: { char b[40]; snprintf(b, 40, "%d / %d", (int)i, (int)a->len); THROW("ArrayIndexOutOfBoundsException", b); }
    ase: THROW("ArrayStoreException", NULL);
    exc: {
      Obj *e = t->exc; t->exc = NULL; int top = 1; char at[200];
      if (!e) { thread_die(t); return; }
      f = t->f; snprintf(at, sizeof at, "%s.%s", f->m->cls->name, f->m->name);
      while (f) {
        m = f->m; c = m->cls; u32 p = (u32)(f->pc - m->code); if (!top && p) p--; int hit = -1;
        for (int x = 0; x < m->nex && hit < 0; x++) if (p >= m->ex[x].start && p < m->ex[x].end) {
          if (!m->ex[x].type) hit = x;
          else { Class *ek = res_class(c, m->ex[x].type); if (!ek) t->exc = NULL; else if (is_sub(e->cls, ek)) hit = x; } }
        if (hit >= 0) { f->sp = (u32*)(f + 1); *f->sp++ = W(e); f->pc = m->code + m->ex[hit].handler; break; }
        if (f->lock) mon_exit(t, f->lock);
        if (m->isClinit) c->state = CS_INITED;
        f = f->prev; t->f = f; top = 0;
      }
      if (!f) { char *s = str_c(((JThrowable*)e)->msg); jlog(T("EXCEPTION non geree: %s: %s (dans %s)", "EXCEPTION not handled: %s: %s (in %s)"), e->cls->name, s, at); free(s); thread_die(t); return; }
      LOAD(); break; }
  }
}
