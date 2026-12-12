// JPEG (stb_image, domaine public)
#include "vm.h"
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_SIMD
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#ifdef __GNUC__
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "stb_image.h"
int img_info(const u8 *d, u32 n, int *w, int *h) { int c; return stbi_info_from_memory(d, (int)n, w, h, &c) && *w > 0 && *h > 0 && *w <= 2048 && *h <= 2048; }
int img_decode(const u8 *d, u32 n, u32 *out, int w, int h, int *alpha) {
  int a, b, c; u8 *p = stbi_load_from_memory(d, (int)n, &a, &b, &c, 4); if (!p) return -1; int al = 0;
  if (a == w && b == h) for (int i = 0; i < w * h; i++) { u8 *q = p + i * 4; out[i] = (u32)q[3] << 24 | q[0] << 16 | q[1] << 8 | q[2]; if (q[3] != 255) al = 1; }
  stbi_image_free(p); *alpha = al; return a == w && b == h ? 0 : -1;
}
