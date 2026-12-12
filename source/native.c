// Methodes natives appelees par la bibliotheque Java (javalib/)
#include "vm.h"
#include "vm_int.h"
#include "audio.h"
#include <math.h>

#define N(name) static int name(u32 *a)
#define RET(v) do { a[0] = (u32)(v); return N_OK; } while (0)
#define RETP(v) do { a[0] = W(v); return N_OK; } while (0)
#define NPE() do { vm_throw("java/lang/NullPointerException", NULL); return N_OK; } while (0)
#define IOOB() do { vm_throw("java/lang/ArrayIndexOutOfBoundsException", NULL); return N_OK; } while (0)
static s64 gl(u32 *p) { s64 v; memcpy(&v, p, 8); return v; }
static void pl(u32 *p, s64 v) { memcpy(p, &v, 8); }
static double gd(u32 *p) { double v; memcpy(&v, p, 8); return v; }
static void pd(u32 *p, double v) { memcpy(p, &v, 8); }
static u16 *chars(JString *s) { return (u16*)ADATA(s->v) + s->off; }

// ---------- file d'evenements
static Ev evq[64]; static int evh, evt;
void ev_push(int type, int x, int y) { int n = (evt + 1) & 63; if (n == evh) return; evq[evt].type = type; evq[evt].a = x; evq[evt].b = y; evt = n; vm_kick(); }
int ev_pop(Ev *e) { if (evh == evt) return 0; *e = evq[evh]; evh = (evh + 1) & 63; return 1; }
void ev_clear(void) { evh = evt = 0; }

// ---------- java.lang
N(o_getClass) { RETP(class_obj(((Obj*)P(a[0]))->cls)); }
N(o_hash) { RET(a[0] >> 3); }
N(o_notify) { mon_notify(P(a[0]), 0); return N_OK; }
N(o_notifyAll) { mon_notify(P(a[0]), 1); return N_OK; }
N(o_wait) { mon_wait(P(a[0]), gl(a + 1)); return N_OK; }
N(c_forName) {
  if (!a[0]) NPE();
  char *s = str_c(P(a[0])); for (char *p = s; *p; p++) if (*p == '.') *p = '/';
  char path[300]; snprintf(path, 300, "%s.class", s); int ok = s[0] == '[';
  for (int z = 0; z < 2 && !ok; z++) { Zip *q = z ? &zGame : &zLib; for (int i = 0; i < q->n && !ok; i++) ok = !strcmp(q->e[i].name, path); }
  Class *k = NULL; if (ok) k = class_load(s); else vm_throw("java/lang/ClassNotFoundException", s);
  free(s); if (k) a[0] = W(class_obj(k)); return N_OK;
}
N(c_newInstance) {
  Class *k = ((JClass*)P(a[0]))->k;
  if (k->isArr || (k->flags & 0x600)) { vm_throw("java/lang/InstantiationException", k->name); return N_OK; }
  if (start_init(cur, k)) return N_RETRY;
  Method *m = find_own(k, "<init>", "()V"); if (!m) { vm_throw("java/lang/InstantiationException", k->name); return N_OK; }
  Obj *o = new_obj(k); if (!o) return N_OK;
  Frame *f = cur->f; u32 *loc = a + 1; // le retour du constructeur remet sp = loc : l'objet reste dans a[0]
  if (!push_frame(cur, m, loc)) return N_OK;
  loc[0] = W(o); a[0] = W(o); f->sp = a + 1; return N_FRAME;
}
N(c_name) { char b[300]; snprintf(b, 300, "%s", ((JClass*)P(a[0]))->k->name); for (char *p = b; *p; p++) if (*p == '/') *p = '.'; RETP(new_str(b)); }
N(c_isInstance) { RET(a[1] ? is_sub(((Obj*)P(a[1]))->cls, ((JClass*)P(a[0]))->k) : 0); }
N(c_isAssignable) { if (!a[1]) NPE(); RET(is_sub(((JClass*)P(a[1]))->k, ((JClass*)P(a[0]))->k)); }
N(c_isInterface) { RET((((JClass*)P(a[0]))->k->flags & 0x200) != 0); }
N(c_isArray) { RET(((JClass*)P(a[0]))->k->isArr); }
N(s_arraycopy) {
  Arr *s = P(a[0]), *d = P(a[2]); s32 sp = (s32)a[1], dp = (s32)a[3], n = (s32)a[4];
  if (!s || !d) NPE();
  if (!s->cls->isArr || !d->cls->isArr || s->cls->et != d->cls->et) { vm_throw("java/lang/ArrayStoreException", NULL); return N_OK; }
  if (sp < 0 || dp < 0 || n < 0 || sp > s->len - n || dp > d->len - n) IOOB();
  int e = s->cls->esz; memmove((u8*)ADATA(d) + ((u32)dp << e), (u8*)ADATA(s) + ((u32)sp << e), (u32)n << e); return N_OK;
}
static int npres; // images montrees
N(s_time) { // un jeu qui attend en lisant l'heure sans fin laisse la main au dessin
  if (cur->tPres != npres) { cur->tPres = npres; cur->tCnt = 0; } else if (++cur->tCnt > 24) budget = 0;
  pl(a, vm_ms()); return N_OK; }
N(t_current) { RETP(cur->jo); }
N(t_start) {
  JThread *t = P(a[0]); if (t->t) { vm_throw("java/lang/IllegalThreadStateException", NULL); return N_OK; }
  Method *m = find_method(t->h.cls, "run", "()V"); t->t = thread_new((Obj*)t, m, a[0]); return N_OK;
}
// Beaucoup de jeux dorment une duree fixe apres chaque image (ex. 60 ms) : sur une machine lente, le temps de dessin s'y ajoute. On le retire de la pause.
N(t_sleep) {
  s64 ms = gl(a), now = vm_ms(); if (ms < 1) ms = 1; VThread *t = cur;
  if (ms >= 20 && ms <= 250) {
    int w = now - t->zFrom > 10000 ? 10000 : (int)(now - t->zFrom); if (w < 0) w = 0;
    if (ms != t->zArg || npres == t->zPres) { t->zArg = ms; t->zSame = 0; t->zMin = 10000; t->zMax = 0; }
    else { if (w < t->zMin) t->zMin = w; if (w > t->zMax) t->zMax = w; if (t->zSame < 99) t->zSame++; }
    t->zPres = npres; if (t->zSame >= 8 && t->zMax - t->zMin >= 3) { ms -= w; if (ms < 5) ms = 5; }
  } else if (ms > 4) t->zSame = 0;
  t->zFrom = now + ms; t->state = TS_SLEEP; t->wake = now + ms; budget = 0; return N_OK;
}
N(t_yield) { budget = 0; return N_OK; }
N(t_alive) { RET(((JThread*)P(a[0]))->t != NULL); }
N(r_free) { pl(a, heap_free()); return N_OK; }
N(r_total) { pl(a, heap_total()); return N_OK; }
N(s_locale) { RETP(new_str(T("fr-FR", "en-US"))); }
N(r_gc) { if (gc_since > 6u << 20) vm_gc(); return N_OK; }
N(nop1) { return N_OK; } // conversions bit a bit : float<->int, double<->long
#define MATH(n, e) N(n) { double x = gd(a); pd(a, e); return N_OK; }
MATH(m_sin, sin(x)) MATH(m_cos, cos(x)) MATH(m_tan, tan(x)) MATH(m_sqrt, sqrt(x)) MATH(m_floor, floor(x)) MATH(m_ceil, ceil(x))
MATH(m_atan, atan(x)) MATH(m_exp, exp(x)) MATH(m_log, log(x)) MATH(m_acos, acos(x)) MATH(m_asin, asin(x))
N(m_pow) { pd(a, pow(gd(a), gd(a + 2))); return N_OK; }
N(m_atan2) { pd(a, atan2(gd(a), gd(a + 2))); return N_OK; }
N(d_str) {
  double x = gd(a); int isf = a[2]; char b[40], o[48];
  if (x != x) RETP(new_str("NaN")); if (x > 1.7e308) RETP(new_str("Infinity")); if (x < -1.7e308) RETP(new_str("-Infinity"));
  for (int p = 1; p <= 17; p++) { snprintf(b, 40, "%.*g", p, x); double y = strtod(b, NULL); if (isf ? (float)y == (float)x : y == x) break; }
  double ax = fabs(x);
  if (strchr(b, 'e') && ax >= 1e-3 && ax < 1e7) snprintf(b, 40, "%.1f", x);
  char *e = strchr(b, 'e');
  if (e) { int ex = atoi(e + 1); *e = 0; snprintf(o, 48, "%s%sE%d", b, strchr(b, '.') ? "" : ".0", ex); }
  else snprintf(o, 48, "%s%s", b, strchr(b, '.') ? "" : ".0");
  RETP(new_str(o));
}
N(d_parse) {
  if (!a[0]) NPE();
  char *s = str_c(P(a[0])), *e; double v = strtod(s, &e); while (*e == ' ') e++;
  if (*e == 'f' || *e == 'F' || *e == 'd' || *e == 'D') e++;
  if (e == s || *e) vm_throw("java/lang/NumberFormatException", s); else pd(a, v); free(s); return N_OK;
}
// ---------- String
N(st_charAt) { JString *s = P(a[0]); s32 i = (s32)a[1]; if ((u32)i >= (u32)s->cnt) { char b[16]; snprintf(b, 16, "%d", (int)i); vm_throw("java/lang/StringIndexOutOfBoundsException", b); return N_OK; } RET(chars(s)[i]); }
N(st_equals) { JString *s = P(a[0]), *o = P(a[1]); if (s == o) RET(1); if (!o || o->h.cls != cString || o->cnt != s->cnt) RET(0); RET(!memcmp(chars(s), chars(o), s->cnt * 2)); }
N(st_hash) { JString *s = P(a[0]); u16 *c = chars(s); u32 h = 0; for (int i = 0; i < s->cnt; i++) h = h * 31 + c[i]; RET(h); }
N(st_indexOf) { JString *s = P(a[0]); s32 i = (s32)a[2]; u16 *c = chars(s); if (i < 0) i = 0; for (; i < s->cnt; i++) if (c[i] == a[1]) RET(i); RET(-1); }
N(st_intern) { char *c = str_c(P(a[0])); JString *s = literal(intern(c, -1)); free(c); RETP(s); }

// ---------- Graphics
static int surf(JGraphics *g, Surf *s) {
  if (g->half) { s->w = (g->w + 1) >> 1; s->h = (g->h_ + 1) >> 1; if (!g->px || g->px->len < s->w * s->h) return 0; s->px = ADATA(g->px); s->x0 = (g->x0 + 1) >> 1; s->y0 = (g->y0 + 1) >> 1; s->x1 = (g->x1 + 1) >> 1; s->y1 = (g->y1 + 1) >> 1; return s->x0 < s->x1 && s->y0 < s->y1; }
  if (!g->px || g->px->len < g->w * g->h_) return 0;
  s->px = ADATA(g->px); s->w = g->w; s->h = g->h_; s->x0 = g->x0; s->y0 = g->y0; s->x1 = g->x1; s->y1 = g->y1; return s->x0 < s->x1 && s->y0 < s->y1;
}
#define G Surf s; JGraphics *g = P(a[0]); if (!surf(g, &s)) return N_OK; u32 col = (u32)g->color; s32 tx = g->tx, ty = g->ty; (void)col; (void)tx; (void)ty; s32 *q = (s32*)a;
static void hint(JGraphics *g, int x, int y, int w, int h) { if (scr_guess < 0 && g->w == scrW && g->h_ == scrH) scr_draw(x, y, w, h); if (x <= 0 && y <= 0 && x + w >= 120 && y + h >= 120 && g->w == scrW && g->h_ == scrH) scr_hint(x + w, y + h); }
N(g_hint) { s32 *q = (s32*)a; hint(P(a[0]), q[1], q[2], q[3], q[4]); return N_OK; }
static void hfill(Surf *s, int x, int y, int w, int h, u32 c) { if (w <= 0 || h <= 0) return; int xa = (x + 1) >> 1, xb = (x + w + 1) >> 1, ya = (y + 1) >> 1, yb = (y + h + 1) >> 1; if (xa == xb) xa--; if (ya == yb) ya--; g_fill(s, xa, ya, xb - xa, yb - ya, c); }
#define HF (g->half ? 1 : 0) // coordonnees divisees par 2
N(g_nFill) { G hint(g, q[1] + tx, q[2] + ty, q[3], q[4]); if (g->half) { hfill(&s, q[1] + tx, q[2] + ty, q[3], q[4], col); return N_OK; } g_fill(&s, q[1] + tx, q[2] + ty, q[3], q[4], col); return N_OK; }
N(g_nLine) { G g_line(&s, (q[1] + tx) >> HF, (q[2] + ty) >> HF, (q[3] + tx) >> HF, (q[4] + ty) >> HF, col); return N_OK; }
N(g_nArc) { G g_arc(&s, (q[1] + tx) >> HF, (q[2] + ty) >> HF, q[3] >> HF, q[4] >> HF, q[5], q[6], col, q[7]); return N_OK; }
N(g_nRound) { G g_round(&s, (q[1] + tx) >> HF, (q[2] + ty) >> HF, q[3] >> HF, q[4] >> HF, q[5] >> HF, col); return N_OK; }
N(g_nTri) { G g_tri(&s, (q[1] + tx) >> HF, (q[2] + ty) >> HF, (q[3] + tx) >> HF, (q[4] + ty) >> HF, (q[5] + tx) >> HF, (q[6] + ty) >> HF, col); return N_OK; }
N(g_nBlit) { // src, offset, stride, w, h, transform, dx, dy, alpha
  G Arr *src = P(a[1]); if (!src) NPE(); s32 off = q[2], st = q[3], w = q[4], h = q[5]; if (w <= 0 || h <= 0) return N_OK;
  if (q[9] & 2) { // source stockee un point sur deux
    int sw = (st + 1) >> 1, sx = st > 0 ? off % st : 0, sy = st > 0 ? off / st : 0; if (off < 0 || st <= 0 || (s64)sw * ((sy + h + 1) >> 1) > src->len) IOOB();
    g_blit_src2(&s, ADATA(src), sw, sx, sy, w, h, q[6] & 7, q[7] + tx, q[8] + ty, HF); return N_OK; }
  s64 lo = off, hi = off, e = (s64)st * (h - 1); if (e < 0) lo += e; else hi += e; hi += w;
  if (lo < 0 || hi > src->len) IOOB();
  if (q[6] < 4) hint(g, q[7] + tx, q[8] + ty, w, h); else hint(g, q[7] + tx, q[8] + ty, h, w);
  if (g->half) g_blit_half(&s, (u32*)ADATA(src) + off, st, w, h, q[6] & 7, q[7] + tx, q[8] + ty, q[9]); else
  g_blit(&s, (u32*)ADATA(src) + off, st, w, h, q[6] & 7, q[7] + tx, q[8] + ty, q[9]); return N_OK;
}
N(g_nText) { // String, off, len, x, y
  G JString *t = P(a[1]); if (!t) NPE(); s32 o = q[2], n = q[3]; if (o < 0 || n < 0 || o + n > t->cnt) { vm_throw("java/lang/StringIndexOutOfBoundsException", NULL); return N_OK; }
  if (g->half) g_text_half(&s, chars(t) + o, n, q[4] + tx, q[5] + ty, g->font, col); else
  g_text(&s, chars(t) + o, n, q[4] + tx, q[5] + ty, g->font, col); return N_OK;
}
N(f_width) { JString *t = P(a[0]); s32 o = (s32)a[1], n = (s32)a[2]; if (!t) NPE(); if (o < 0 || n < 0 || o + n > t->cnt) { vm_throw("java/lang/StringIndexOutOfBoundsException", NULL); return N_OK; } RET(g_textw(chars(t) + o, n, a[3])); }
N(f_height) { RET(g_fonth(a[0])); }
N(f_base) { RET(g_fontbase(a[0])); }

// ---------- jgl.Native
static Arr *bytes(const u8 *d, u32 n) { Arr *r = new_arr("[B", (int)n); if (r) memcpy(ADATA(r), d, n); return r; }
N(n_present) { Arr *p = P(a[0]); s32 w = (s32)a[1], h = (s32)a[2]; npres++; if (p && p->len >= w * h) plat_present(ADATA(p), w, h); return N_OK; }
N(n_event) { Arr *o = P(a[0]); s32 *d = ADATA(o); Ev e; if (!ev_pop(&e)) RET(0); d[0] = e.type; d[1] = e.a; d[2] = e.b; RET(1); }
N(n_wait) { if (evh != evt) return N_OK; cur->state = TS_SLEEP; cur->wake = vm_ms() + (s32)a[0]; budget = 0; return N_OK; }
N(n_kick) { vm_kick(); return N_OK; }
N(n_bind) { JThread *t = P(a[0]); cur->jo = (Obj*)t; t->t = cur; cur->ev = 1; return N_OK; }
N(n_quit) { vm_quit = 1; budget = 0; return N_OK; }
N(n_half) { RET(scr_half); }
N(n_scrW) { RET(scrW); }
N(n_scrH) { RET(scrH); }
N(n_resource) { if (!a[0]) NPE(); char *s = str_c(P(a[0])); u32 n; u8 *d = zip_read(&zGame, s, &n); free(s); if (!d) RET(0); Arr *r = bytes(d, n); free(d); RETP(r); }
static Arr *file_bytes(const char *p) {
  FILE *f = fopen(p, "rb"); if (!f) return NULL; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
  Arr *r = n < 0 ? NULL : new_arr("[B", (int)n); if (r) fread(ADATA(r), 1, n, f); fclose(f); return r;
}
N(n_jad) { char p[260]; snprintf(p, 260, "%s", jarPath); int n = (int)strlen(p); if (n > 4) strcpy(p + n - 4, ".jad"); RETP(file_bytes(p)); }
static void spath(char *o, int sz, u32 name) { char *s = str_c(P(name)); snprintf(o, sz, "%s/%s", saveDir, s); free(s); }
N(n_load) { char p[512]; spath(p, 512, a[0]); RETP(file_bytes(p)); }
N(n_store) { // ecriture dans un fichier temporaire puis renommage : pas de sauvegarde tronquee
  char p[512], t[520]; spath(p, 512, a[0]); snprintf(t, 520, "%s.tmp", p); Arr *d = P(a[1]); s32 n = (s32)a[2]; if (!d) NPE(); if (n < 0 || n > d->len) IOOB();
  FILE *f = fopen(t, "wb"); if (!f) RET(0);
  int ok = fwrite(ADATA(d), 1, n, f) == (size_t)n; if (fclose(f)) ok = 0;
  if (ok) { remove(p); ok = rename(t, p) == 0; } RET(ok);
}
N(n_delete) { char p[512]; spath(p, 512, a[0]); RET(remove(p) == 0); }
N(n_log) { char *s = str_c(P(a[0])); jlog("%s", s); free(s); return N_OK; }
N(n_png) { // data, off, len, info[3] -> int[]
  Arr *d = P(a[0]), *inf = P(a[3]); s32 o = (s32)a[1], n = (s32)a[2]; int w, h, al = 0; if (!d || !inf) NPE(); if (o < 0 || n < 0 || o > d->len - n) IOOB();
  u8 *p = (u8*)ADATA(d) + o; int png = !png_size(p, n, &w, &h); if (!png && !img_info(p, n, &w, &h)) RET(0);
  Arr *px = new_arr("[I", w * h); if (!px) return N_OK;
  if (png ? png_decode(p, n, ADATA(px), &al) : img_decode(p, n, ADATA(px), w, h, &al)) RET(0);
  s32 *i = ADATA(inf); i[0] = w; i[1] = h; i[2] = al; RETP(px);
}
N(n_input) { // titre, initial, max, flags
  char *t = str_c(P(a[0])), *i = str_c(P(a[1])), out[1024]; int ok = plat_input(t, i, a[2], a[3], out, sizeof out); free(t); free(i); RETP(ok ? new_str(out) : NULL);
}
N(n_sndNew) { Arr *d = P(a[0]); if (!d) NPE(); RET(snd_new(ADATA(d), (u32)d->len, (int)a[1])); }
N(n_sndPlay) { RET(snd_play((int)a[0], (int)a[1])); }
N(n_sndStop) { snd_stop((int)a[0]); return N_OK; }
N(n_sndState) { RET(snd_playing((int)a[0])); }
N(n_sndFree) { snd_free((int)a[0]); return N_OK; }
N(n_sndVol) { snd_vol((int)a[0], (int)a[1]); return N_OK; }
N(n_sndTime) { RET(snd_ms((int)a[0], (int)a[1])); }
N(n_sndSeek) { snd_seek((int)a[0], (int)a[1]); return N_OK; }
N(n_sndTone) { snd_tone((int)a[0], (int)a[1], (int)a[2]); return N_OK; }
static const struct { const char *c, *n; NativeFn f; } tab[] = {
  {"java/lang/Object","getClass",o_getClass},{"java/lang/Object","hashCode",o_hash},{"java/lang/Object","notify",o_notify},{"java/lang/Object","notifyAll",o_notifyAll},{"java/lang/Object","wait",o_wait},
  {"java/lang/Class","forName",c_forName},{"java/lang/Class","newInstance",c_newInstance},{"java/lang/Class","getName",c_name},{"java/lang/Class","isInstance",c_isInstance},
  {"java/lang/Class","isAssignableFrom",c_isAssignable},{"java/lang/Class","isInterface",c_isInterface},{"java/lang/Class","isArray",c_isArray},
  {"java/lang/System","arraycopy",s_arraycopy},{"java/lang/System","currentTimeMillis",s_time},{"java/lang/System","identityHashCode",o_hash},
  {"java/lang/Thread","currentThread",t_current},{"java/lang/Thread","start",t_start},{"java/lang/Thread","sleep",t_sleep},{"java/lang/Thread","yield",t_yield},{"java/lang/Thread","isAlive",t_alive},
  {"java/lang/Runtime","free",r_free},{"java/lang/Runtime","total",r_total},{"java/lang/System","gc",r_gc},{"java/lang/System","locale",s_locale},
  {"java/lang/Float","floatToIntBits",nop1},{"java/lang/Float","intBitsToFloat",nop1},{"java/lang/Double","doubleToLongBits",nop1},{"java/lang/Double","longBitsToDouble",nop1},
  {"java/lang/Double","str",d_str},{"java/lang/Double","parseDouble",d_parse},
  {"java/lang/Math","sin",m_sin},{"java/lang/Math","cos",m_cos},{"java/lang/Math","tan",m_tan},{"java/lang/Math","sqrt",m_sqrt},{"java/lang/Math","floor",m_floor},{"java/lang/Math","ceil",m_ceil},
  {"java/lang/Math","atan",m_atan},{"java/lang/Math","exp",m_exp},{"java/lang/Math","log",m_log},{"java/lang/Math","acos",m_acos},{"java/lang/Math","asin",m_asin},{"java/lang/Math","pow",m_pow},{"java/lang/Math","atan2",m_atan2},
  {"java/lang/String","charAt",st_charAt},{"java/lang/String","equals",st_equals},{"java/lang/String","hashCode",st_hash},{"java/lang/String","idx",st_indexOf},{"java/lang/String","intern",st_intern},
  {"javax/microedition/lcdui/Graphics","nFill",g_nFill},{"javax/microedition/lcdui/Graphics","nLine",g_nLine},{"javax/microedition/lcdui/Graphics","nArc",g_nArc},{"javax/microedition/lcdui/Graphics","nRound",g_nRound},
  {"javax/microedition/lcdui/Graphics","nTri",g_nTri},{"javax/microedition/lcdui/Graphics","nBlit",g_nBlit},{"javax/microedition/lcdui/Graphics","nText",g_nText},{"javax/microedition/lcdui/Graphics","hint",g_hint},
  {"javax/microedition/lcdui/Font","width",f_width},{"javax/microedition/lcdui/Font","height",f_height},{"javax/microedition/lcdui/Font","base",f_base},
  {"jgl/Native","present",n_present},{"jgl/Native","nextEvent",n_event},{"jgl/Native","waitEvent",n_wait},{"jgl/Native","kick",n_kick},{"jgl/Native","bind",n_bind},{"jgl/Native","quit",n_quit},{"jgl/Native","half",n_half},{"jgl/Native","screenW",n_scrW},{"jgl/Native","screenH",n_scrH},
  {"jgl/Native","resource",n_resource},{"jgl/Native","jad",n_jad},{"jgl/Native","load",n_load},{"jgl/Native","store",n_store},{"jgl/Native","delete",n_delete},{"jgl/Native","log",n_log},{"jgl/Native","png",n_png},{"jgl/Native","input",n_input},
  {"jgl/Native","sndNew",n_sndNew},{"jgl/Native","sndPlay",n_sndPlay},{"jgl/Native","sndStop",n_sndStop},{"jgl/Native","sndState",n_sndState},{"jgl/Native","sndFree",n_sndFree},{"jgl/Native","sndVol",n_sndVol},{"jgl/Native","sndTime",n_sndTime},{"jgl/Native","sndSeek",n_sndSeek},{"jgl/Native","sndTone",n_sndTone},
};
NativeFn native_find(const char *cls, const char *name) {
  for (size_t i = 0; i < sizeof tab / sizeof *tab; i++) if (!strcmp(tab[i].n, name) && !strcmp(tab[i].c, cls)) return tab[i].f;
  return NULL;
}
