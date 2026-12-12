package javax.microedition.lcdui.game;
import javax.microedition.lcdui.*;
public class Sprite extends Layer {
    public static final int TRANS_NONE = 0, TRANS_MIRROR_ROT180 = 1, TRANS_MIRROR = 2, TRANS_ROT180 = 3, TRANS_MIRROR_ROT270 = 4, TRANS_ROT90 = 5, TRANS_ROT270 = 6, TRANS_MIRROR_ROT90 = 7;
    private Image img; private int fw, fh, n, per, pos, t, rx, ry, cx, cy, cw, ch; private int[] seq;
    public Sprite(Image i) { this(i, i.getWidth(), i.getHeight()); }
    public Sprite(Image i, int w, int h) { init(i, w, h); cw = w; ch = h; seq(null); size(); }
    public Sprite(Sprite s) { img = s.img; fw = s.fw; fh = s.fh; n = s.n; per = s.per; pos = s.pos; t = s.t; rx = s.rx; ry = s.ry; cx = s.cx; cy = s.cy; cw = s.cw; ch = s.ch; seq = s.seq; x = s.x; y = s.y; w = s.w; h = s.h; vis = s.vis; }
    private void init(Image i, int w, int h) { if (w < 1 || h < 1 || i.getWidth() % w != 0 || i.getHeight() % h != 0) throw new IllegalArgumentException(); img = i; fw = w; fh = h; per = i.getWidth() / w; n = per * (i.getHeight() / h); }
    private void seq(int[] s) { if (s == null) { seq = new int[n]; for (int i = 0; i < n; i++) seq[i] = i; } else { seq = new int[s.length]; System.arraycopy(s, 0, seq, 0, s.length); } pos = 0; }
    private void size() { w = t >= 4 ? fh : fw; h = t >= 4 ? fw : fh; }
    private int px(int a, int b) { switch (t) { case 2: case 3: return fw - 1 - a; case 4: return b; case 5: return fh - 1 - b; case 6: return b; case 7: return fh - 1 - b; } return a; }
    private int py(int a, int b) { switch (t) { case 1: case 3: return fh - 1 - b; case 4: return a; case 5: return a; case 6: return fw - 1 - a; case 7: return fw - 1 - a; } return b; }
    public void setImage(Image i, int w, int h) { int rX = getRefPixelX(), rY = getRefPixelY(), old = n; boolean sz = w != fw || h != fh; init(i, w, h); if (n < old) seq(null); if (sz) { cx = cy = 0; cw = w; ch = h; size(); setRefPixelPosition(rX, rY); } }
    public void defineReferencePixel(int a, int b) { rx = a; ry = b; }
    public void setRefPixelPosition(int a, int b) { x = a - px(rx, ry); y = b - py(rx, ry); }
    public int getRefPixelX() { return x + px(rx, ry); } public int getRefPixelY() { return y + py(rx, ry); }
    public void setTransform(int k) { if (k < 0 || k > 7) throw new IllegalArgumentException(); int a = getRefPixelX(), b = getRefPixelY(); t = k; size(); setRefPixelPosition(a, b); }
    public void setFrame(int i) { if (i < 0 || i >= seq.length) throw new IndexOutOfBoundsException(); pos = i; } public final int getFrame() { return pos; } public int getRawFrameCount() { return n; } public int getFrameSequenceLength() { return seq.length; }
    public void nextFrame() { pos = (pos + 1) % seq.length; } public void prevFrame() { pos = (pos + seq.length - 1) % seq.length; } public void setFrameSequence(int[] s) { seq(s); }
    public void defineCollisionRectangle(int a, int b, int c, int d) { if (c < 0 || d < 0) throw new IllegalArgumentException(); cx = a; cy = b; cw = c; ch = d; }
    public final void paint(Graphics g) { int f = seq[pos]; g.drawRegion(img, f % per * fw, f / per * fh, fw, fh, t, x, y, 0); }
    private int[] box() { int a = px(cx, cy), b = py(cx, cy), c = px(cx + cw - 1, cy + ch - 1), d = py(cx + cw - 1, cy + ch - 1); return new int[]{x + Math.min(a, c), y + Math.min(b, d), x + Math.max(a, c) + 1, y + Math.max(b, d) + 1}; }
    private int[] pixels() { int f = seq[pos]; Image r = Image.createImage(img, f % per * fw, f / per * fh, fw, fh, t); int[] p = new int[w * h]; r.getRGB(p, 0, w, 0, 0, w, h); return p; }
    private static boolean hit(int[] A, int ax, int ay, int aw, int[] B, int bx, int by, int bw, int x0, int y0, int x1, int y1, int bh, int ah) { for (int j = y0; j < y1; j++) { if (j - ay < 0 || j - ay >= ah || j - by < 0 || j - by >= bh) continue; for (int i = x0; i < x1; i++) { if (i < ax || i >= ax + aw || i < bx || i >= bx + bw) continue; if (A[(j - ay) * aw + i - ax] >>> 24 != 0 && (B == null || B[(j - by) * bw + i - bx] >>> 24 != 0)) return true; } } return false; }
    public final boolean collidesWith(Sprite s, boolean pp) { if (!vis || !s.vis) return false; int[] a = box(), b = s.box(); int x0 = Math.max(a[0], b[0]), y0 = Math.max(a[1], b[1]), x1 = Math.min(a[2], b[2]), y1 = Math.min(a[3], b[3]); if (x0 >= x1 || y0 >= y1) return false; return !pp || hit(pixels(), x, y, w, s.pixels(), s.x, s.y, s.w, x0, y0, x1, y1, s.h, h); }
    public final boolean collidesWith(Image i, int ix, int iy, boolean pp) { if (!vis) return false; int[] a = box(); int iw = i.getWidth(), ih = i.getHeight(), x0 = Math.max(a[0], ix), y0 = Math.max(a[1], iy), x1 = Math.min(a[2], ix + iw), y1 = Math.min(a[3], iy + ih); if (x0 >= x1 || y0 >= y1) return false; if (!pp) return true; int[] p = new int[iw * ih]; i.getRGB(p, 0, iw, 0, 0, iw, ih); return hit(pixels(), x, y, w, p, ix, iy, iw, x0, y0, x1, y1, ih, h); }
    public final boolean collidesWith(TiledLayer l, boolean pp) { if (!vis || !l.vis) return false; int[] a = box(); int tw = l.getCellWidth(), th = l.getCellHeight(), x0 = Math.max(a[0], l.x), y0 = Math.max(a[1], l.y), x1 = Math.min(a[2], l.x + l.w), y1 = Math.min(a[3], l.y + l.h); if (x0 >= x1 || y0 >= y1) return false; int[] p = null; for (int j = (y0 - l.y) / th; j <= (y1 - 1 - l.y) / th; j++) for (int i = (x0 - l.x) / tw; i <= (x1 - 1 - l.x) / tw; i++) if (l.solid(i, j) != 0) { if (!pp) return true; if (p == null) p = pixels(); int cX = l.x + i * tw, cY = l.y + j * th; if (hit(p, x, y, w, null, cX, cY, tw, Math.max(x0, cX), Math.max(y0, cY), Math.min(x1, cX + tw), Math.min(y1, cY + th), th, h)) return true; } return false; }
}
