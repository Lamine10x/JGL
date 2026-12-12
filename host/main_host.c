// Banc d'essai PC : host.exe lib.jar jeu.jar duree_ms sortie.bmp [t:code ...]   (code = touche MIDP)
#include "../source/audio.h"
#include <windows.h>
#include <stdarg.h>
int scrW = 240, scrH = 320; char saveDir[256], jarPath[256];
static int npres; static u32 *frame; static int fw, fh; static s64 t0, dur; static int nkey; static struct { int t, k, st, x, y, d; } keys[256];
void jlog(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); puts(""); fflush(stdout); }
s64 plat_ms(void) { FILETIME f; GetSystemTimePreciseAsFileTime(&f); return (s64)(((u64)f.dwHighDateTime << 32 | f.dwLowDateTime) / 10000) - 11644473600000LL; }
void plat_sleep(int ms) { Sleep(ms); }
static void shot(const char *n);
void plat_poll(void) {
  s64 t = plat_ms() - t0;
  static FILE *sf; static s64 mixed; static int run; static s64 lt; if (!sf) sf = fopen("snd.raw", "wb"); if (t0 != lt) { lt = t0; run++; mixed = 0; } // son -> snd.raw (1re partie)
  while (mixed < t * SND_RATE / 1000) { s16 b[SND_BLK]; snd_mix(b, SND_BLK); mixed += SND_BLK; if (run == 1) fwrite(b, 2, SND_BLK, sf); } fflush(sf);
  for (int i = 0; i < nkey; i++) {
    if (keys[i].st == 0 && t >= keys[i].t) { if (keys[i].x >= 0) ev_push(4, keys[i].x, keys[i].y); else ev_push(1, keys[i].k, 0); keys[i].st = 1; }
    else if (keys[i].st == 1 && t >= keys[i].t + keys[i].d) { if (keys[i].x >= 0) ev_push(6, keys[i].x, keys[i].y); else ev_push(2, keys[i].k, 0); keys[i].st = 2; }
  }
  static int ns; static s64 nt; const char *ce = getenv("CAPTURES"); if (ce && t >= nt) { char n[40]; snprintf(n, 40, "s%02d.bmp", ns++); shot(n); nt = t + atoi(ce); printf("@ips %d\n", (int)(npres * 1000 / atoi(ce))); npres = 0; }
  if (t > dur) { ev_push(8, 0, 0); dur += 1000; }
}
void plat_present(const u32 *p, int w, int h) { npres++; if (w * h != fw * fh) frame = realloc(frame, w * h * 4); fw = w; fh = h; memcpy(frame, p, w * h * 4); }
static void shot(const char *n) {
  if (!frame) return; FILE *f = fopen(n, "wb"); u8 b[54] = {'B', 'M'}; u32 x;
  x = 54; memcpy(b + 10, &x, 4); x = 40; memcpy(b + 14, &x, 4); x = fw; memcpy(b + 18, &x, 4); x = -fh; memcpy(b + 22, &x, 4); b[26] = 1; b[28] = 32;
  fwrite(b, 1, 54, f); fwrite(frame, 4, fw * fh, f); fclose(f);
}
int plat_input(const char *t, const char *i, int m, int f, char *o, int n) { snprintf(o, n, "%s", "clavier"); return 1; }
static LONG WINAPI crash(EXCEPTION_POINTERS *e) {
  static int once; if (once++) ExitProcess(4);
  printf("CRASH %08lx a %p (base %p)\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress, (void*)GetModuleHandle(NULL)); fflush(stdout);
  if (cur) { int n = 0; for (Frame *f = cur->f; f && n < 12; f = f->prev, n++) printf("  %s.%s%s pc=%d\n", f->m->cls->name, f->m->name, f->m->desc, (int)(f->pc - f->m->code)); }
  fflush(stdout); ExitProcess(3); return 0;
}
int main(int c, char **v) {
  ULONG sg = 65536; SetThreadStackGuarantee(&sg); AddVectoredExceptionHandler(1, crash);
  for (int i = 5; i < c; i++) { char *q = strchr(v[i], ':') + 1, *z; keys[nkey].t = atoi(v[i]); keys[nkey].x = -1; keys[nkey].d = (z = strchr(q, '/')) ? atoi(z + 1) : 60; if (*q == 'T') sscanf(q + 1, "%d,%d", &keys[nkey].x, &keys[nkey].y); else keys[nkey].k = atoi(q); nkey++; } // t:code ou t:Tx,y, puis /duree
  if (getenv("TAILLE")) sscanf(getenv("TAILLE"), "%dx%d", &scrW, &scrH);
  scr_half = scrW >= 480 && scrH >= 480 && !getenv("NET");
  if (getenv("VITESSE")) vm_speed = atoi(getenv("VITESSE"));
  strcpy(saveDir, "."); strcpy(jarPath, v[2]);
  for (int run = 0; run < (getenv("UNE") ? 1 : 2); run++) { // deux fois : verifie que la VM se relance proprement
    t0 = plat_ms(); dur = run ? 1500 : atoi(v[3]); if (run) nkey = 0;
    ev_clear(); int r = vm_start(v[1], v[2]); printf("vm_start=%d\n", r); if (!r) vm_run();
    if (scr_guess >= 0) printf("taille devinee : %dx%d\n", scr_sizes[scr_guess][0], scr_sizes[scr_guess][1]);
    printf("libre %u / %u Ko\n", heap_free() >> 10, heap_total() >> 10); vm_free();
    if (!run && frame) {
      shot(v[4]);
    }
  }
  return 0;
}
