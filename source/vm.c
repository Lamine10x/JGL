// VM : classes, tas, GC, threads verts, moniteurs (l'interpreteur est dans interp.c)
#include "vm.h"
#include "vm_int.h"
#include "audio.h"
#include <setjmp.h>

VThread *cur; int budget, vm_quit; Zip zGame, zLib; Class *cString;
static VThread *threads; static Class *classes[256]; static char *permChunks; static u32 permLeft; static u8 *permPtr;
static u32 *cstackBase;

// ---------- memoire permanente (liberee a la fin du jeu)
static void *perm(u32 n) {
  n = (n + 7) & ~7u;
  if (n > permLeft) {
    u32 sz = n > 65000 ? n : 65000; char *c = calloc(1, sz + 8);
    if (!c) { jlog("perm: plus de memoire"); exit(1); }
    *(char**)c = permChunks; permChunks = c; permPtr = (u8*)c + 8; permLeft = sz;
  }
  void *r = permPtr; permPtr += n; permLeft -= n; return r;
}
typedef struct IStr { struct IStr *next; JString *js; u16 len; char s[1]; } IStr;
static IStr *itab[2048];
const char *intern(const char *s, int len) {
  if (len < 0) len = (int)strlen(s);
  u32 h = 5381; for (int i = 0; i < len; i++) h = h * 33 + (u8)s[i];
  IStr **b = &itab[h & 2047];
  for (IStr *e = *b; e; e = e->next) if (e->len == len && !memcmp(e->s, s, len)) return e->s;
  IStr *e = perm(sizeof(IStr) + len); e->next = *b; e->len = len; memcpy(e->s, s, len); e->s[len] = 0; *b = e; return e->s;
}
JString *literal(const char *s) { // s doit deja etre interne
  IStr *e = (IStr*)(s - offsetof(IStr, s)); if (!e->js) e->js = new_str(s); return e->js;
}

// ---------- tas : listes libres segregees + gros blocs
typedef struct FreeB { Class *z; u32 size; struct FreeB *next; } FreeB;  // z==0 : libre ; z==1 : 8 octets perdus
static u8 *heapRaw, *heap, *heapEnd; static u32 *obits; static FreeB *bins[64], *big; static u32 freeBytes; u32 gc_since;
#define MINB 16
static u32 osize(Obj *o) {
  u32 n = o->cls->isArr ? sizeof(Arr) + ((u32)((Arr*)o)->len << o->cls->esz) : sizeof(Obj) + o->cls->slots * 4;
  n = (n + 7) & ~7u; return n < MINB ? MINB : n;
}
static void fput(u8 *p, u32 n) {
  if (n < MINB) { if (n) { ((FreeB*)p)->z = (Class*)1; ((FreeB*)p)->size = 0; } return; }
  FreeB *f = (FreeB*)p; f->z = 0; f->size = n;
  FreeB **b = n < 512 ? &bins[n >> 3] : &big; f->next = *b; *b = f; freeBytes += n;
}
static void *fget(u32 n) {
  FreeB *f = NULL;
  if (n < 512) for (u32 i = n >> 3; i < 64; i++) if (bins[i]) { f = bins[i]; bins[i] = f->next; break; }
  if (!f) {
    if (n >= 16384) { // gros objet : pris a la fin du bloc libre le plus haut
      FreeB **bp = NULL; for (FreeB **q = &big; *q; q = &(*q)->next) if ((*q)->size >= n && (!bp || *q > *bp)) bp = q;
      if (!bp) return NULL; f = *bp; *bp = f->next; u32 sz = f->size; freeBytes -= sz; if (sz > n) fput((u8*)f, sz - n); return (u8*)f + (sz - n);
    }
    FreeB **p = &big; while (*p && (*p)->size < n) p = &(*p)->next;
    if (!*p) return NULL; f = *p; *p = f->next;
  }
  freeBytes -= f->size; if (f->size > n) fput((u8*)f + n, f->size - n);
  return f;
}
static int heap_init(void) {
  static const int mb[] = {40, 36, 32, 28, 24, 20, 16, 12, 8}; u32 sz = 0;
  for (int i = 0; i < 9 && !heapRaw; i++) { sz = (u32)mb[i] << 20; heapRaw = malloc(sz + 16); if (heapRaw && i < 8) { void *rest = malloc(9 << 20); if (!rest) { free(heapRaw); heapRaw = NULL; } free(rest); } } // garder 9 Mo pour le son, les images et les classes
  if (!heapRaw) return -1;
  heap = (u8*)(((uintptr_t)heapRaw + 15) & ~(uintptr_t)15); heapEnd = heap + sz;
  if (!(obits = calloc(1, sz / 64 + 8))) return -1;
  memset(bins, 0, sizeof bins); big = NULL; freeBytes = 0; gc_since = 0; fput(heap, sz); return 0;
}
u32 heap_free(void) { return freeBytes; }
u32 heap_total(void) { return (u32)(heapEnd - heap); }
static Obj *mstack[8192]; static int msp, moverflow;
static void mark(Obj *o) { if (!o || (o->info & 1)) return; o->info |= 1; if (msp < 8192) mstack[msp++] = o; else moverflow = 1; }
static void scan_obj(Obj *o) {
  Class *c = o->cls;
  if (c->isArr) { if (c->et == 'L') { Obj **d = ADATA(o); for (int i = ((Arr*)o)->len; i--;) mark(d[i]); } }
  else { u32 *s = SLOTS(o); for (int i = 0; i < c->nref; i++) mark((Obj*)(uintptr_t)s[c->refs[i]]); }
}
static void drain(void) { while (msp) scan_obj(mstack[--msp]); }
// Pointeur possible (piles Java et C balayees de facon conservatrice)
static void mark_maybe(u32 v) {
  u8 *p = (u8*)(uintptr_t)v; if (p < heap || p >= heapEnd || (v & 7)) return;
  u32 b = (u32)(p - heap) >> 3;
  if (obits[b >> 5] >> (b & 31) & 1) { mark((Obj*)p); if (msp > 4000) drain(); }
}
static void mark_range(u32 *a, u32 *b) { for (; a < b; a++) mark_maybe(*a); }
static void gc_mark_c(void) {
  jmp_buf jb; memset(&jb, 0, sizeof jb); setjmp(jb);
  mark_range((u32*)&jb, (u32*)(&jb + 1));
  mark_range((u32*)&jb, cstackBase);
}
static FreeB **gcTail;
static void gc_release(u8 *run, u32 k) {
  if (k >= 512) { FreeB *f = (FreeB*)run; f->z = 0; f->size = k; f->next = NULL; *gcTail = f; gcTail = &f->next; freeBytes += k; }
  else fput(run, k);
}
void vm_gc(void) {
  msp = 0; moverflow = 0; gc_since = 0;
  gc_mark_c();
  for (VThread *t = threads; t; t = t->next) {
    mark(t->jo); mark(t->exc); mark(t->wobj);
    if (t->f) { u32 *top = (u32*)(t->f + 1) + t->f->m->maxStack + 8; mark_range(t->stk, top > t->end ? t->end : top); }
  }
  for (int i = 0; i < 256; i++) for (Class *c = classes[i]; c; c = c->next) { mark(c->jc); if (c->statics) mark_range(c->statics, c->statics + c->nstat); }
  for (int i = 0; i < 2048; i++) for (IStr *e = itab[i]; e; e = e->next) mark((Obj*)e->js);
  drain();
  while (moverflow) {
    moverflow = 0;
    for (u8 *p = heap; p < heapEnd;) {
      FreeB *f = (FreeB*)p;
      if (f->z == 0) p += f->size; else if (f->z == (Class*)1) p += 8;
      else { Obj *o = (Obj*)p; u32 n = osize(o); if (o->info & 1) { scan_obj(o); drain(); } p += n; }
    }
  }
  memset(bins, 0, sizeof bins); big = NULL; freeBytes = 0; gcTail = &big; u8 *run = NULL;
  for (u8 *p = heap; p < heapEnd;) {
    Obj *o = (Obj*)p; u32 n;
    if (o->cls == NULL) n = ((FreeB*)p)->size;
    else if (o->cls == (Class*)1) n = 8;
    else {
      n = osize(o);
      if (o->info & 1) { o->info &= ~1u; if (run) { gc_release(run, (u32)(p - run)); run = NULL; } p += n; continue; }
      u32 b = (u32)(p - heap) >> 3; obits[b >> 5] &= ~(1u << (b & 31));
    }
    if (!run) run = p;
    p += n;
  }
  if (run) gc_release(run, (u32)(heapEnd - run));
}
static Obj *halloc(Class *c, u32 n) {
  n = (n + 7) & ~7u; if (n < MINB) n = MINB;
  void *p = fget(n);
  if (!p) {
    vm_gc(); p = fget(n);
    if (!p) { jlog(T("OutOfMemory: %u octets demandes", "OutOfMemory: %u bytes requested"), (unsigned)n); u32 mx = 0; for (FreeB *f = big; f; f = f->next) if (f->size > mx) mx = f->size; jlog("memoire : %u libres, plus grand bloc %u", (unsigned)freeBytes, (unsigned)mx); vm_throw("java/lang/OutOfMemoryError", NULL); return NULL; }
  }
  gc_since += n; memset(p, 0, n); Obj *o = p; o->cls = c;
  u32 b = (u32)((u8*)p - heap) >> 3; obits[b >> 5] |= 1u << (b & 31); return o;
}
Obj *new_obj(Class *k) { return halloc(k, sizeof(Obj) + k->slots * 4); }
Arr *arr_of(Class *k, int n) {
  if (n < 0) { vm_throw("java/lang/NegativeArraySizeException", NULL); return NULL; }
  if (n > (32 << 20)) { vm_throw("java/lang/OutOfMemoryError", NULL); return NULL; }
  Arr *a = (Arr*)halloc(k, sizeof(Arr) + ((u32)n << k->esz)); if (a) a->len = n; return a;
}
Arr *new_arr(const char *cls, int n) { Class *k = class_load(cls); return k ? arr_of(k, n) : NULL; }
JString *new_str(const char *s) {
  int n = 0; for (const u8 *p = (const u8*)s; *p; p++) if ((*p & 0xc0) != 0x80) n++;
  Arr *a = new_arr("[C", n); if (!a) return NULL;
  u16 *d = ADATA(a); int i = 0;
  for (const u8 *p = (const u8*)s; *p && i < n;) {
    u32 c = *p++;
    if (c >= 0xe0) { c = (c & 15) << 12; if (*p) c |= (*p++ & 63) << 6; if (*p) c |= *p++ & 63; }
    else if (c >= 0xc0) { c = (c & 31) << 6; if (*p) c |= *p++ & 63; }
    d[i++] = (u16)c;
  }
  JString *j = (JString*)new_obj(cString); if (j) { j->v = a; j->cnt = i; } return j;
}
char *str_c(JString *s) {
  if (!s || !s->v) { char *e = malloc(5); strcpy(e, "null"); return e; }
  u16 *d = (u16*)ADATA(s->v) + s->off; char *o = malloc(s->cnt * 3 + 1), *w = o;
  for (int i = 0; i < s->cnt; i++) {
    u32 c = d[i];
    if (c < 128) *w++ = (char)c;
    else if (c < 2048) { *w++ = (char)(0xc0 | c >> 6); *w++ = (char)(0x80 | (c & 63)); }
    else { *w++ = (char)(0xe0 | c >> 12); *w++ = (char)(0x80 | (c >> 6 & 63)); *w++ = (char)(0x80 | (c & 63)); }
  }
  *w = 0; return o;
}
void vm_throw(const char *cls, const char *msg) {
  static int deep;
  if (!cur) { jlog("exception au demarrage: %s %s", cls, msg ? msg : ""); return; }
  if (deep > 2) { jlog("exception en cascade: %s", cls); vm_quit = 1; return; }
  deep++;
  Class *k = class_load(cls); Obj *o = k ? new_obj(k) : NULL;
  if (o) {
    cur->exc = o;
    if (msg) { JString *s = new_str(msg); cur->exc = o; if (s) ((JThrowable*)o)->msg = s; }
  }
  deep--;
}

// ---------- chargement des classes
typedef struct { u8 *p; } Rd;
static u32 r1(Rd *r) { return *r->p++; }
static u32 r2(Rd *r) { u32 v = (u32)r->p[0] << 8 | r->p[1]; r->p += 2; return v; }
static u32 r4(Rd *r) { u32 v = r2(r) << 16; v |= r2(r); return v; }
static u32 chash(const char *s) { u32 h = 0; while (*s) h = h * 31 + (u8)*s++; return h & 255; }
static void reg(Class *c) { u32 h = chash(c->name); c->next = classes[h]; classes[h] = c; }
static Class *make_array(const char *name) {
  Class *c = perm(sizeof *c), *el = NULL; char e = name[1];
  c->name = intern(name, -1); c->isArr = 1; c->state = CS_INITED; c->flags = 1;
  c->et = e == '[' ? 'L' : e; c->esz = strchr("BZ", e) ? 0 : strchr("CS", e) ? 1 : strchr("JD", e) ? 3 : 2;
  if (c->et == 'L') {
    char b[300];
    if (e == '[') snprintf(b, 300, "%s", name + 1); else { snprintf(b, 300, "%s", name + 2); b[strlen(b) - 1] = 0; }
    if (!(el = class_load(b))) return NULL;
    c->elem = el; el->arr = c;
  }
  c->super = class_load("java/lang/Object"); c->vt = c->super->vt; c->nvt = c->super->nvt; reg(c); return c;
}
static u16 desc_slots(const char *d, u16 *ret) {
  int n = 0; d++;
  while (*d != ')') {
    if (*d == 'J' || *d == 'D') { n += 2; d++; }
    else { n++; while (*d == '[') d++; if (*d == 'L') while (*d != ';') d++; d++; }
  }
  d++; *ret = *d == 'V' ? 0 : (*d == 'J' || *d == 'D') ? 2 : 1; return (u16)n;
}
Method *find_own(Class *k, const char *name, const char *desc) {
  name = intern(name, -1); desc = intern(desc, -1);
  for (int i = 0; i < k->nm; i++) if (k->m[i].name == name && k->m[i].desc == desc) return &k->m[i];
  return NULL;
}
Method *lookup(Class *k, const char *name, const char *desc) { // noms internes
  for (Class *c = k; c; c = c->super) for (int i = 0; i < c->nm; i++) if (c->m[i].name == name && c->m[i].desc == desc) return &c->m[i];
  for (Class *c = k; c; c = c->super) for (int i = 0; i < c->nifs; i++) { Method *m = lookup(c->ifs[i], name, desc); if (m) return m; }
  return NULL;
}
Method *find_method(Class *k, const char *name, const char *desc) { return lookup(k, intern(name, -1), intern(desc, -1)); }
static Class *define(u8 *data) {
  Rd r = {data}; if (r4(&r) != 0xCAFEBABE) return NULL; r4(&r);
  Class *c = perm(sizeof *c); c->ncp = (u16)r2(&r); c->tag = perm(c->ncp); c->cp = perm(c->ncp * 4);
  for (int i = 1; i < c->ncp; i++) {
    int t = c->tag[i] = (u8)r1(&r);
    switch (t) {
      case 1: { int n = r2(&r); c->cp[i] = W(intern((char*)r.p, n)); r.p += n; break; }
      case 3: case 4: c->cp[i] = r4(&r); break;
      case 5: case 6: c->cp[i + 1] = r4(&r); c->cp[i] = r4(&r); i++; break;
      case 7: case 8: case 16: c->cp[i] = r2(&r); break;
      case 9: case 10: case 11: case 12: case 18: c->cp[i] = r4(&r); break;
      case 15: r.p += 3; break;
      default: return NULL;
    }
  }
  c->flags = (u16)r2(&r); c->name = UTF(c->cp[r2(&r)]); int sup = r2(&r);
  if (sup) { if (!(c->super = class_load(UTF(c->cp[sup])))) return NULL; }
  c->nifs = (u16)r2(&r); c->ifs = perm(c->nifs * sizeof(Class*) + 4);
  for (int i = 0; i < c->nifs; i++) if (!(c->ifs[i] = class_load(UTF(c->cp[r2(&r)])))) return NULL;
  c->nf = (u16)r2(&r); c->f = perm(c->nf * sizeof(Field) + 4); c->slots = c->super ? c->super->slots : 0;
  u16 *cv = calloc(c->nf + 1, 2); int refs = c->super ? c->super->nref : 0;
  for (int i = 0; i < c->nf; i++) {
    Field *f = &c->f[i]; f->cls = c; f->flags = (u16)r2(&r); f->name = UTF(r2(&r)); f->desc = UTF(r2(&r));
    f->wide = *f->desc == 'J' || *f->desc == 'D';
    if (f->flags & 8) { f->slot = c->nstat; c->nstat += 1 + f->wide; }
    else { f->slot = c->slots; c->slots += 1 + f->wide; if (*f->desc == 'L' || *f->desc == '[') refs++; }
    for (int a = r2(&r); a--;) { const char *n = UTF(r2(&r)); u32 l = r4(&r); if (!strcmp(n, "ConstantValue")) cv[i] = (u16)(r.p[0] << 8 | r.p[1]); r.p += l; }
  }
  c->statics = perm(c->nstat * 4 + 8); c->refs = perm(refs * 2 + 2);
  if (c->super) { c->nref = c->super->nref; memcpy(c->refs, c->super->refs, c->nref * 2); }
  for (int i = 0; i < c->nf; i++) {
    Field *f = &c->f[i];
    if (f->flags & 8) f->addr = c->statics + f->slot; else if (*f->desc == 'L' || *f->desc == '[') c->refs[c->nref++] = f->slot;
  }
  c->nm = (u16)r2(&r); c->m = perm(c->nm * sizeof(Method) + 4); int nvt = c->super ? c->super->nvt : 0;
  for (int i = 0; i < c->nm; i++) {
    Method *m = &c->m[i]; m->cls = c; m->flags = (u16)r2(&r); m->name = UTF(r2(&r)); m->desc = UTF(r2(&r)); m->vt = -1;
    m->args = desc_slots(m->desc, &m->ret) + (m->flags & 8 ? 0 : 1); m->isClinit = !strcmp(m->name, "<clinit>");
    for (int a = r2(&r); a--;) {
      const char *n = UTF(r2(&r)); u32 l = r4(&r); u8 *next = r.p + l;
      if (!strcmp(n, "Code")) {
        m->maxStack = (u16)r2(&r); m->maxLocals = (u16)r2(&r); u32 cl = r4(&r);
        m->code = perm(cl + 1); memcpy(m->code, r.p, cl); interp_fuse(c, m->code, cl); r.p += cl;
        m->nex = (u16)r2(&r); m->ex = perm(m->nex * sizeof(ExEnt) + 4);
        for (int e = 0; e < m->nex; e++) { m->ex[e].start = (u16)r2(&r); m->ex[e].end = (u16)r2(&r); m->ex[e].handler = (u16)r2(&r); m->ex[e].type = (u16)r2(&r); }
      }
      r.p = next;
    }
    if (m->flags & 0x100) { m->native = native_find(c->name, m->name); if (!m->native) jlog("natif absent: %s.%s", c->name, m->name); }
  }
  c->vt = perm((nvt + c->nm) * sizeof(Method*) + 4); if (c->super) memcpy(c->vt, c->super->vt, nvt * sizeof(Method*));
  if (!(c->flags & 0x200)) for (int i = 0; i < c->nm; i++) {
    Method *m = &c->m[i]; if ((m->flags & 8) || m->name[0] == '<') continue;
    int j = nvt;
    if (!(m->flags & 2)) for (j = 0; j < nvt; j++) if (c->vt[j]->name == m->name && c->vt[j]->desc == m->desc && !(c->vt[j]->flags & 2)) break;
    if (j == nvt) nvt++;
    c->vt[j] = m; m->vt = (s16)j;
  }
  c->nvt = (u16)nvt; reg(c);
  if (!strcmp(c->name, "java/lang/String")) cString = c;
  for (int i = 0; i < c->nf; i++) if ((c->f[i].flags & 8) && cv[i]) {
    Field *f = &c->f[i]; int k = cv[i];
    if (c->tag[k] == 8 || c->tag[k] == 108) { if (cString) f->addr[0] = W(literal(UTF(c->cp[k]))); }
    else { f->addr[0] = c->cp[k]; if (f->wide) f->addr[1] = c->cp[k + 1]; }
  }
  free(cv); return c;
}
Class *class_load(const char *name) {
  for (Class *c = classes[chash(name)]; c; c = c->next) if (!strcmp(c->name, name)) return c;
  if (name[0] == '[') return make_array(name);
  char path[300]; snprintf(path, 300, "%s.class", name);
  u32 sz; u8 *d = zip_read(&zLib, path, &sz); if (!d) d = zip_read(&zGame, path, &sz);
  if (!d) { jlog("classe introuvable: %s", name); vm_throw("java/lang/NoClassDefFoundError", name); return NULL; }
  Class *c = define(d); free(d);
  if (!c && cur && !cur->exc) { jlog("classe invalide: %s", name); vm_throw("java/lang/NoClassDefFoundError", name); }
  return c;
}
int is_sub(Class *a, Class *b) {
  if (a == b) return 1;
  if (b->isArr) { if (!a->isArr || a->et != 'L' || b->et != 'L') return 0; return is_sub(a->elem, b->elem); }
  if (!(b->flags & 0x200)) { for (a = a->super; a; a = a->super) if (a == b) return 1; return 0; }
  for (; a; a = a->super) for (int i = 0; i < a->nifs; i++) if (is_sub(a->ifs[i], b)) return 1;
  return 0;
}
Obj *class_obj(Class *k) {
  if (!k->jc) { Class *jc = class_load("java/lang/Class"); JClass *o = (JClass*)new_obj(jc); if (!o) return NULL; o->k = k; k->jc = (Obj*)o; }
  return k->jc;
}
Class *arr_class(Class *e) {
  if (!e->arr) { char b[300]; if (e->isArr) snprintf(b, 300, "[%s", e->name); else snprintf(b, 300, "[L%s;", e->name); e->arr = class_load(b); }
  return e->arr;
}
// ---------- resolution du pool de constantes (tag + 100 = resolu)
Class *res_class(Class *c, int i) {
  if (c->tag[i] == 107) return (Class*)P(c->cp[i]);
  Class *k = class_load(UTF(c->cp[i])); if (k) { c->cp[i] = W(k); c->tag[i] = 107; } return k;
}
Method *res_method(Class *c, int i) {
  if (c->tag[i] >= 110) return (Method*)P(c->cp[i]);
  u32 v = c->cp[i], nt = c->cp[v & 0xffff]; Class *k = res_class(c, v >> 16); if (!k) return NULL;
  if (k->isArr) k = k->super;
  Method *m = lookup(k, UTF(nt >> 16), UTF(nt & 0xffff));
  if (!m && (k->flags & 0x200)) m = lookup(class_load("java/lang/Object"), UTF(nt >> 16), UTF(nt & 0xffff));
  if (!m) { char b[300]; snprintf(b, 300, "%s.%s%s", k->name, UTF(nt >> 16), UTF(nt & 0xffff)); jlog("methode absente: %s", b); vm_throw("java/lang/NoSuchMethodError", b); return NULL; }
  c->tag[i] += 100; c->cp[i] = W(m); return m;
}
static Field *find_field(Class *k, const char *n, const char *d) {
  for (; k; k = k->super) {
    for (int i = 0; i < k->nf; i++) if (k->f[i].name == n && k->f[i].desc == d) return &k->f[i];
    for (int i = 0; i < k->nifs; i++) { Field *f = find_field(k->ifs[i], n, d); if (f) return f; }
  }
  return NULL;
}
Field *res_field(Class *c, int i) {
  if (c->tag[i] == 109) return (Field*)P(c->cp[i]);
  u32 v = c->cp[i], nt = c->cp[v & 0xffff]; Class *k = res_class(c, v >> 16); if (!k) return NULL;
  Field *f = find_field(k, UTF(nt >> 16), UTF(nt & 0xffff));
  if (!f) { char b[300]; snprintf(b, 300, "%s.%s", k->name, UTF(nt >> 16)); jlog("champ absent: %s", b); vm_throw("java/lang/NoSuchFieldError", b); return NULL; }
  c->tag[i] = 109; c->cp[i] = W(f); return f;
}

// ---------- frames, initialisation de classe
int push_frame(VThread *t, Method *m, u32 *loc) {
  Frame *n = (Frame*)(loc + m->maxLocals);
  if ((u32*)(n + 1) + m->maxStack + 16 > t->end) { jlog("pile pleine: %s.%s", m->cls->name, m->name); vm_throw("java/lang/StackOverflowError", NULL); return 0; }
  n->prev = t->f; n->m = m; n->pc = m->code; n->loc = loc; n->sp = (u32*)(n + 1); n->lock = NULL; t->f = n; return 1;
}
// Renvoie 1 si l'instruction doit etre rejouee (frame <clinit> empile, attente ou exception)
int start_init(VThread *t, Class *k) {
  if (k->state == CS_INITED || (k->state == CS_INITING && k->initT == t)) return 0;
  if (k->state == CS_INITING) { t->state = TS_SLEEP; t->wake = vm_ms() + 2; budget = 0; return 1; }
  int pushed = 0;
  for (; k; k = k->super) {
    if (k->state != CS_LOADED) continue;
    Method *m = NULL; for (int i = 0; i < k->nm; i++) if (k->m[i].isClinit) m = &k->m[i];
    if (!m) { k->state = CS_INITED; continue; }
    k->state = CS_INITING; k->initT = t;
    if (!push_frame(t, m, (u32*)(t->f + 1) + t->f->m->maxStack + 2)) return 1;
    pushed = 1;
  }
  return pushed;
}

// ---------- moniteurs et threads
#define NMON 512
typedef struct { VThread *owner; int n; Obj *o; } Mon; static Mon mons[NMON];
static Mon *mon_of(Obj *o) { return o->info >> 16 ? &mons[o->info >> 16] : NULL; }
int mon_enter(VThread *t, Obj *o) {
  Mon *m = mon_of(o);
  if (!m) {
    int i; for (i = 1; i < NMON; i++) if (!mons[i].n) break;
    if (i == NMON) { jlog("trop de moniteurs"); return 1; }
    mons[i].owner = t; mons[i].n = 1; mons[i].o = o; o->info = (o->info & 0xffff) | (u32)i << 16; return 1;
  }
  if (m->owner == t) { m->n++; return 1; }
  return 0;
}
int mon_exit(VThread *t, Obj *o) {
  Mon *m = mon_of(o); if (!m || m->owner != t) return 0;
  if (--m->n == 0) { o->info &= 0xffff; m->o = NULL; } return 1;
}
int mon_wait(Obj *o, s64 ms) {
  Mon *m = mon_of(o); if (!m || m->owner != cur) { vm_throw("java/lang/IllegalMonitorStateException", NULL); return 0; }
  cur->saved = m->n; m->n = 0; m->o = NULL; o->info &= 0xffff;
  cur->wobj = o; cur->state = TS_WAIT; cur->wake = ms > 0 ? vm_ms() + ms : 0; budget = 0; return 1;
}
int mon_notify(Obj *o, int all) {
  Mon *m = mon_of(o); if (!m || m->owner != cur) { vm_throw("java/lang/IllegalMonitorStateException", NULL); return 0; }
  for (VThread *t = threads; t; t = t->next) if (t->state == TS_WAIT && t->wobj == o) { t->state = TS_REACQ; if (!all) break; }
  return 1;
}
void thread_die(VThread *t) {
  t->state = TS_DEAD; t->f = NULL; t->exc = NULL;
  for (int i = 1; i < NMON; i++) if (mons[i].n && mons[i].owner == t) { mons[i].n = 0; mons[i].o->info &= 0xffff; }
  if (t->jo) ((JThread*)t->jo)->t = NULL;
}
VThread *thread_new(Obj *jo, Method *m, u32 arg0) {
  VThread *t = calloc(1, sizeof *t); int n = 12288;
  if (!t || !(t->stk = calloc(n, 4))) { free(t); vm_throw("java/lang/OutOfMemoryError", "thread"); return NULL; }
  t->end = t->stk + n; t->jo = jo; t->stk[0] = arg0; push_frame(t, m, t->stk);
  VThread **p = &threads; while (*p) p = &(*p)->next; *p = t; return t;
}
void vm_kick(void) { if (threads && threads->state == TS_SLEEP) threads->wake = 0; } // reveille la boucle principale
static int runnable(VThread *t, s64 now) {
  Mon *m;
  switch (t->state) {
    case TS_RUN: return 1;
    case TS_SLEEP: if (now < t->wake) return 0; t->state = TS_RUN; return 1;
    case TS_BLOCK: if (mon_of(t->wobj)) return 0; t->state = TS_RUN; t->wobj = NULL; return 1;
    case TS_WAIT: if (!t->wake || now < t->wake) return 0; t->state = TS_REACQ; // puis reacquisition
    case TS_REACQ:
      if (mon_of(t->wobj)) return 0;
      mon_enter(t, t->wobj); if ((m = mon_of(t->wobj))) m->n = t->saved;
      t->wobj = NULL; t->state = TS_RUN; return 1;
  }
  return 0;
}
int vm_speed = 100; static s64 clk0;
s64 vm_ms(void) { return clk0 + (plat_ms() - clk0) * vm_speed / 100; }
int vm_start(const char *lib, const char *jar) {
  scr_reset(); clk0 = plat_ms(); vm_quit = 0; cur = NULL; u32 x; cstackBase = &x + 1; Class *k;
  if (heap_init()) return -1; if (zip_open(&zLib, lib)) return -2; if (zip_open(&zGame, jar)) return -3;
  if (!class_load("java/lang/Object") || !class_load("java/lang/String") || !(k = class_load("jgl/Boot"))) return -4;
  Method *m = find_own(k, "main", "()V"); if (!m) return -4;
  k->state = CS_INITED; thread_new(NULL, m, 0); return 0;
}
void vm_run(void) {
  u32 base[4] = {0}; cstackBase = base + 4; VThread *last = NULL; s64 lastPoll = 0;
  while (!vm_quit && threads) {
    for (VThread **p = &threads; *p;) {
      VThread *d = *p; if (d->state != TS_DEAD) { p = &d->next; continue; }
      if (d == last) last = NULL; if (d == cur) cur = NULL;
      *p = d->next; free(d->stk); free(d);
    }
    if (!threads) break;
    s64 now = vm_ms(); if (now - lastPoll >= 8 || now < lastPoll) { plat_poll(); lastPoll = now; }
    VThread *pick = NULL, *t = last && last->next ? last->next : threads, *st = t;
    do { if (runnable(t, now)) { pick = t; break; } t = t->next ? t->next : threads; } while (t != st);
    if (!pick) {
      s64 w = 8;
      for (t = threads; t; t = t->next) if ((t->state == TS_SLEEP || (t->state == TS_WAIT && t->wake)) && t->wake - now < w) w = t->wake - now;
      w = w * 100 / vm_speed; plat_sleep(w < 1 ? 1 : (int)w); continue;
    }
    last = pick; interp(pick);
  }
}
void vm_free(void) {
  while (threads) { VThread *t = threads; threads = t->next; free(t->stk); free(t); }
  snd_reset(); zip_close(&zGame); zip_close(&zLib); free(heapRaw); free(obits); heapRaw = NULL; obits = NULL;
  while (permChunks) { char *c = permChunks; permChunks = *(char**)c; free(c); }
  permLeft = 0; memset(classes, 0, sizeof classes); memset(itab, 0, sizeof itab); memset(mons, 0, sizeof mons); interp_reset();
  cString = NULL; cur = NULL;
}
