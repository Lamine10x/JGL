// Musique d'ambiance du menu, composee pour JGL : fabrique un petit fichier MIDI en memoire
typedef struct { u8 *p; u32 wait; } Mus;
static void mus_len(Mus *m) { u32 v = m->wait; m->wait = 0; if (v >= 16384) *m->p++ = 0x80 | v >> 14; if (v >= 128) *m->p++ = 0x80 | (v >> 7 & 127); *m->p++ = v & 127; }
static void mus_ev(Mus *m, int a, int b, int c) { mus_len(m); *m->p++ = (u8)a; *m->p++ = (u8)b; if (c >= 0) *m->p++ = (u8)c; }
static u8 *mus_begin(Mus *m, int ch, int prog, int vol) { memcpy(m->p, "MTrk\0\0\0", 8); u8 *t = m->p; m->p += 8; m->wait = 0; mus_ev(m, 0xc0 | ch, prog, -1); mus_ev(m, 0xb0 | ch, 7, vol); return t; }
static void mus_end(Mus *m, u8 *t) { mus_len(m); *m->p++ = 0xff; *m->p++ = 0x2f; *m->p++ = 0; u32 n = (u32)(m->p - t - 8); t[4] = n >> 24; t[5] = n >> 16; t[6] = n >> 8; t[7] = (u8)n; }
static void mus_note(Mus *m, int ch, int key, int vel, int on, int len) { if (key) mus_ev(m, 0x90 | ch, key, vel); m->wait += on; if (key) mus_ev(m, 0x80 | ch, key, 0); m->wait += len - on; }
#define MUS_MAX 6000
static u32 music_make(u8 *buf, int dark) { // dark : theme sombre, en mineur
  static const u8 ch[2][8][3] = {{{60,64,67},{57,60,64},{53,57,60},{55,59,62},{60,64,67},{52,55,59},{53,57,60},{55,59,62}}, {{57,60,64},{53,57,60},{48,52,55},{55,59,62},{57,60,64},{50,53,57},{53,57,60},{52,56,59}}};
  static const u8 mel[2][32] = {{0,0,0,0,0,0,0,0,76,0,79,0,72,0,74,76,77,0,76,72,74,0,0,0,79,76,74,72,71,0,67,0}, {0,0,0,0,0,0,0,0,72,0,71,69,72,0,0,0,76,0,74,0,71,0,74,0,72,71,69,0,68,0,64,0}};
  static const u8 arp[8] = {0, 1, 2, 3, 2, 1, 2, 4}; static const u8 hd[] = {'M','T','h','d',0,0,0,6,0,1,0,4,0,96};
  memcpy(buf, hd, 14); Mus m = {buf + 14, 0}; u8 *t = mus_begin(&m, 0, 73, 40); // nappe
  mus_len(&m); m.p[0] = 0xff; m.p[1] = 0x51; m.p[2] = 3; u32 us = dark ? 882000 : 789000; m.p[3] = us >> 16; m.p[4] = us >> 8; m.p[5] = (u8)us; m.p += 6;
  for (int b = 0; b < 16; b++) { const u8 *c = ch[dark][b & 7]; for (int i = 0; i < 3; i++) mus_ev(&m, 0x90, c[i], 50); m.wait += 370; for (int i = 0; i < 3; i++) mus_ev(&m, 0x80, c[i], 0); m.wait += 14; }
  mus_end(&m, t); t = mus_begin(&m, 1, 33, 75); for (int b = 0; b < 16; b++) { int k = ch[dark][b & 7][0] - 24; mus_note(&m, 1, k, 70, 200, 240); mus_note(&m, 1, b & 1 ? k + 7 : k, 50, 110, 144); }
  mus_end(&m, t); t = mus_begin(&m, 2, 11, 52); for (int b = 0; b < 16; b++) { const u8 *c = ch[dark][b & 7]; for (int i = 0; i < 8; i++) { int a = arp[i]; mus_note(&m, 2, (i == 5 && b % 4 == 3) ? 0 : c[a % 3] + (a / 3) * 12 + 12, i ? 48 : 62, 40, 48); } }
  mus_end(&m, t); t = mus_begin(&m, 3, 4, 62); for (int i = 0; i < 64; i++) mus_note(&m, 3, mel[dark][i & 31], 62, 88, 96); // la melodie dure 8 mesures, jouee deux fois
  mus_end(&m, t); return (u32)(m.p - buf);
}
