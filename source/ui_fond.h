// Fonds animes du launcher : un decor par theme (inclus par ui.c)
enum { F_BUB, F_STAR, F_EMB, F_LEAF, F_FLY, F_HEART, F_CANDY, F_RAIN, F_SNOW, F_BLOCK };
static const u8 fondKind[NTHEME] = {F_BUB, F_STAR, F_EMB, F_LEAF, F_FLY, F_HEART, F_CANDY, F_RAIN, F_STAR, F_SNOW, F_BLOCK};
#define NF 26
static struct { float x, y, v, ph; int z, c; } fp[NF]; static u32 fSeed = 12345;
static int frnd(int n) { fSeed = fSeed * 1103515245u + 12345; return (int)((fSeed >> 16) % (u32)n); }
static void fond_init(void) { for (int i = 0; i < NF; i++) { fp[i].x = (float)frnd(400); fp[i].y = (float)(frnd(260) - 10); fp[i].ph = frnd(628) / 100.f; fp[i].v = .5f + frnd(100) / 100.f; fp[i].z = frnd(3); fp[i].c = frnd(4); } }
static void fond_move(int ms) {
  static const s8 vy[] = {-18, 0, -34, 20, 0, -16, 18, 127, 18, 22}; int k = fondKind[uiTheme]; float dt = ms / 1000.f;
  for (int i = 0; i < NF; i++) {
    float sw = sinf(fp[i].ph); fp[i].ph += dt * 1.6f; if (fp[i].ph > 6.2832f) fp[i].ph -= 6.2832f;
    fp[i].y += vy[k] * (k == F_RAIN ? 1.6f : 1.f) * fp[i].v * dt;
    if (k == F_STAR) fp[i].x -= 4 * fp[i].v * dt; else if (k == F_FLY) { fp[i].x += cosf(fp[i].ph) * 16 * dt; fp[i].y += sw * 12 * dt * fp[i].v; } else if (k != F_RAIN && k != F_BLOCK) fp[i].x += sw * 9 * dt;
    if (fp[i].y < -20) { fp[i].y = 259; fp[i].x = (float)frnd(400); } else if (fp[i].y > 275) { fp[i].y = -18; fp[i].x = (float)frnd(400); }
    if (fp[i].x < -10) fp[i].x = 409; else if (fp[i].x > 410) fp[i].x = -9;
  }
}
static void fond_draw(Surf *s) {
  static const u32 candy[4] = {0xffff8fc4, 0xffb5a3f5, 0xff8fdcc0, 0xffffc978}, neon[4] = {0x00e6a0, 0xff5fd2, 0x29c8ff, 0xf2f23a}, leaf[4] = {0xff7a4a14, 0xff8a3a12, 0xff9a6a18, 0xff5f4a1a};
  int kd = fondKind[uiTheme];
  for (int i = 0; i < NF; i++) {
    int x = (int)fp[i].x + D3(-6 + fp[i].z * 2), y = (int)fp[i].y, z = fp[i].z, c = fp[i].c; float tw = .5f + .5f * sinf(fp[i].ph);
    switch (kd) {
      case F_BUB: { int r = 4 + z * 3; g_arc(s, x - r, y - r, 2 * r, 2 * r, 0, 360, 0x142fd0e6, 1); g_arc(s, x - r, y - r, 2 * r, 2 * r, 0, 360, 0x502fd0e6, 0); g_fill(s, x - r / 2, y - r / 2, 2, 2, 0x70ffffff); break; }
      case F_STAR: { u32 col = (uiTheme == 1 ? 0xd9b8ff : 0xffffff) | (u32)(50 + 150 * tw) << 24; g_fill(s, x, y, 2, 2, col); if (z == 2) { u32 d = (col & 0xffffff) | (u32)(70 * tw) << 24; g_fill(s, x - 3, y, 8, 2, d); g_fill(s, x, y - 3, 2, 8, d); } break; }
      case F_EMB: { int a = y * 200 / 240; if (a < 20) a = 20; if (a > 200) a = 200; g_fill(s, x, y, 2 + (z > 0), 2 + (z > 0), (c & 1 ? 0xff8030 : 0xffc040) | (u32)a << 24); break; }
      case F_LEAF: { int a = (int)(6 * cosf(fp[i].ph)) + 1, b = 4 + z; g_tri(s, x - a, y, x + a, y, x, y - b, leaf[c]); g_tri(s, x - a, y, x + a, y, x, y + b, leaf[c]); break; }
      case F_FLY: { u32 a = (u32)(20 + 90 * tw) << 24; g_arc(s, x - 5, y - 5, 10, 10, 0, 360, (a >> 1 & 0xff000000) | 0xc8ff70, 1); g_fill(s, x - 1, y - 1, 2, 2, a * 2 | 0xe8ffb0); break; }
      case F_HEART: { int r = 3 + z; u32 col = c & 1 ? 0xff8e3f78 : 0xffa8508c; g_arc(s, x - 2 * r, y - r, 2 * r, 2 * r, 0, 360, col, 1); g_arc(s, x, y - r, 2 * r, 2 * r, 0, 360, col, 1); g_tri(s, x - 2 * r + 1, y + 1, x + 2 * r - 2, y + 1, x, y + 2 * r, col); break; }
      case F_CANDY: { int r = 6 + z * 2; g_fill(s, x - 1, y + r, 2, r * 2, 0xffe8cfdd); g_arc(s, x - r, y - r, 2 * r, 2 * r, 0, 360, candy[c], 1); int q = r * 2 / 3; g_arc(s, x - q, y - q, 2 * q, 2 * q, 0, 360, 0xffffffff, 1); q = r / 3; g_arc(s, x - q, y - q, 2 * q, 2 * q, 0, 360, candy[c], 1); break; }
      case F_RAIN: { int len = 14 + z * 9; x &= ~7; for (int j = 0; j < len; j += 2) g_fill(s, x, y - j, 1 + (z == 2), 2, neon[c] | (u32)(150 * (len - j) / len) << 24); break; }
      case F_SNOW: { int r = 2 + z; g_arc(s, x - r, y - r, 2 * r, 2 * r, 0, 360, 0xffd9dde2, 1); break; }
      default: { int r = 4 + z * 4; u32 col = (u32)(40 + z * 25) << 24 | 0xffffff; if (c & 1) g_fill(s, x, y, r, r, col); else { g_fill(s, x, y, r, 1, col); g_fill(s, x, y + r - 1, r, 1, col); g_fill(s, x, y + 1, 1, r - 2, col); g_fill(s, x + r - 1, y + 1, 1, r - 2, col); } }
    }
  }
}
