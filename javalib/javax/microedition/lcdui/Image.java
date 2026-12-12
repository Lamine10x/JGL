package javax.microedition.lcdui;
import java.io.IOException;
public class Image {
    int[] px; int w, h; boolean alpha, mut, half; // half : points stockes un sur deux (grands ecrans, voir Native.half)
    private Image(int[] p, int w, int h, boolean a, boolean m) { px = p; this.w = w; this.h = h; alpha = a; mut = m; }
    public static Image createImage(int w, int h) { if (w <= 0 || h <= 0) throw new IllegalArgumentException(); boolean hf = jgl.Native.half() && w * h >= jgl.Native.screenW() * jgl.Native.screenH() * 3 / 4; int[] p = new int[hf ? ((w + 1) >> 1) * ((h + 1) >> 1) : w * h]; int n = p.length; p[0] = -1; for (int k = 1; k < n; k *= 2) System.arraycopy(p, 0, p, k, Math.min(k, n - k)); Image r = new Image(p, w, h, false, true); r.half = hf; return r; }
    public static Image createImage(byte[] d, int o, int n) { int[] inf = new int[3]; int[] p = jgl.Native.png(d, o, n, inf); if (p == null) throw new IllegalArgumentException("image non reconnue"); return new Image(p, inf[0], inf[1], inf[2] != 0, false); }
    public static Image createImage(String s) throws IOException { byte[] b = jgl.Native.resource(s.startsWith("/") ? s.substring(1) : s); if (b == null) throw new IOException(s); try { return createImage(b, 0, b.length); } catch (IllegalArgumentException e) { throw new IOException(s); } }
    public static Image createImage(java.io.InputStream i) throws IOException { byte[] t = new byte[2048]; java.io.ByteArrayOutputStream o = new java.io.ByteArrayOutputStream(); int n; while ((n = i.read(t)) > 0) o.write(t, 0, n); t = o.toByteArray(); try { return createImage(t, 0, t.length); } catch (IllegalArgumentException e) { throw new IOException(); } }
    public static Image createImage(Image s) { return s.mut ? createImage(s, 0, 0, s.w, s.h, 0) : s; }
    public static Image createImage(Image s, int x, int y, int w, int h, int t) { if (w <= 0 || h <= 0) throw new IllegalArgumentException(); int dw = t >= 4 ? h : w, dh = t >= 4 ? w : h; Image r = new Image(new int[dw * dh], dw, dh, s.alpha, false); new Graphics(r).drawRegion(s, x, y, w, h, t, 0, 0, 0); return r; }
    public static Image createRGBImage(int[] d, int w, int h, boolean a) { int[] p = new int[w * h]; Image r = new Image(p, w, h, a, false); if (a || w * h == 0) System.arraycopy(d, 0, p, 0, w * h); else new Graphics(r).drawRGB(d, 0, w, 0, 0, w, h, false); return r; }
    public static Image jglClear(int w, int h, int argb) { int[] p = new int[w * h]; if (argb != 0) for (int i = 0; i < p.length; i++) p[i] = argb; return new Image(p, w, h, true, true); }
    public Graphics getGraphics() { if (!mut) throw new IllegalStateException(); return new Graphics(this); }
    public int getWidth() { return w; }
    public int getHeight() { return h; }
    public boolean isMutable() { return mut; }
    public void getRGB(int[] d, int off, int scan, int x, int y, int w, int h) { if (x < 0 || y < 0 || x + w > this.w || y + h > this.h) throw new IllegalArgumentException(); if (half) { int st = (this.w + 1) >> 1; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) d[off + j * scan + i] = px[((y + j) >> 1) * st + ((x + i) >> 1)]; return; } for (int j = 0; j < h; j++) System.arraycopy(px, (y + j) * this.w + x, d, off + j * scan, w); }
}
