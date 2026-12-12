package javax.microedition.lcdui;
public class Graphics {
    private int[] px; private int w, h, tx, ty, x0, y0, x1, y1, color = 0xff000000, font = 1, half; // ordre connu du code natif
    private Font f = Font.getDefaultFont(); private int style; private final Image img;
    public static final int HCENTER = 1, VCENTER = 2, LEFT = 4, RIGHT = 8, TOP = 16, BOTTOM = 32, BASELINE = 64, SOLID = 0, DOTTED = 1;
    Graphics(Image i) { img = i; px = i.px; w = i.w; h = i.h; x1 = w; y1 = h; half = i.half ? 1 : 0; }
    void reset() { tx = ty = x0 = y0 = 0; x1 = w; y1 = h; color = 0xff000000; style = 0; setFont(null); }
    private native void hint(int x, int y, int w, int h); // taille d'ecran attendue par le jeu
    private native void nFill(int x, int y, int w, int h);
    private native void nLine(int x, int y, int xx, int yy);
    private native void nArc(int x, int y, int w, int h, int s, int e, boolean fill);
    private native void nRound(int x, int y, int w, int h, int r);
    private native void nTri(int a, int b, int c, int d, int e, int f);
    private native void nBlit(int[] s, int off, int stride, int w, int h, int tr, int x, int y, int alpha);
    private native void nText(String s, int o, int n, int x, int y);
    public void translate(int x, int y) { tx += x; ty += y; }
    public int getTranslateX() { return tx; }
    public int getTranslateY() { return ty; }
    public void setColor(int c) { color = c | 0xff000000; }
    public void setColor(int r, int g, int b) { color = 0xff000000 | (r & 255) << 16 | (g & 255) << 8 | (b & 255); }
    public void jglARGB(int c) { color = c; }
    public int getColor() { return color & 0xffffff; }
    public int getRedComponent() { return color >> 16 & 255; }
    public int getGreenComponent() { return color >> 8 & 255; }
    public int getBlueComponent() { return color & 255; }
    public int getGrayScale() { return (getRedComponent() + getGreenComponent() + getBlueComponent()) / 3; }
    public void setGrayScale(int g) { setColor(g, g, g); }
    public int getDisplayColor(int c) { return c & 0xffffff; }
    public int getStrokeStyle() { return style; }
    public void setStrokeStyle(int s) { style = s; }
    public Font getFont() { return f; }
    public void setFont(Font n) { f = n == null ? Font.getDefaultFont() : n; font = f.id; }
    public int getClipX() { return x0 - tx; }
    public int getClipY() { return y0 - ty; }
    public int getClipWidth() { return x1 - x0; }
    public int getClipHeight() { return y1 - y0; }
    void clip(int x, int y, int cw, int ch) { x0 = Math.max(0, x); y0 = Math.max(0, y); x1 = Math.max(x0, Math.min(w, x + cw)); y1 = Math.max(y0, Math.min(h, y + ch)); }
    public void setClip(int x, int y, int cw, int ch) { x += tx; y += ty; if (x <= 0 && y <= 0 && cw >= 120 && ch >= 120) hint(x, y, cw, ch); x0 = Math.max(0, x); y0 = Math.max(0, y); x1 = Math.max(x0, Math.min(w, x + cw)); y1 = Math.max(y0, Math.min(h, y + ch)); }
    public void clipRect(int x, int y, int cw, int ch) { x += tx; y += ty; x1 = Math.min(x1, x + cw); y1 = Math.min(y1, y + ch); x0 = Math.max(x0, x); y0 = Math.max(y0, y); if (x1 < x0) x1 = x0; if (y1 < y0) y1 = y0; }
    public void fillRect(int x, int y, int w, int h) { nFill(x, y, w, h); }
    public void drawLine(int a, int b, int c, int d) { nLine(a, b, c, d); }
    public void drawRect(int x, int y, int w, int h) { if (w < 0 || h < 0) return; nFill(x, y, w + 1, 1); nFill(x, y + h, w + 1, 1); nFill(x, y, 1, h + 1); nFill(x + w, y, 1, h + 1); }
    public void drawArc(int x, int y, int w, int h, int s, int e) { nArc(x, y, w, h, s, e, false); }
    public void fillArc(int x, int y, int w, int h, int s, int e) { nArc(x, y, w, h, s, e, true); }
    public void fillTriangle(int a, int b, int c, int d, int e, int f) { nTri(a, b, c, d, e, f); }
    public void fillRoundRect(int x, int y, int w, int h, int aw, int ah) { nRound(x, y, w, h, Math.min(aw, ah) / 2); }
    public void drawRoundRect(int x, int y, int w, int h, int aw, int ah) { int a = Math.min(aw, w), b = Math.min(ah, h), p = a / 2, q = b / 2; nFill(x + p, y, w - a + 1, 1); nFill(x + p, y + h, w - a + 1, 1); nFill(x, y + q, 1, h - b + 1); nFill(x + w, y + q, 1, h - b + 1); nArc(x, y, a, b, 90, 90, false); nArc(x + w - a, y, a, b, 0, 90, false); nArc(x, y + h - b, a, b, 180, 90, false); nArc(x + w - a, y + h - b, a, b, 270, 90, false); }
    public void drawString(String s, int x, int y, int a) { text(s, 0, s.length(), x, y, a); }
    public void drawSubstring(String s, int o, int n, int x, int y, int a) { text(s, o, n, x, y, a); }
    public void drawChar(char c, int x, int y, int a) { text(String.valueOf(c), 0, 1, x, y, a); }
    public void drawChars(char[] c, int o, int n, int x, int y, int a) { text(new String(c, o, n), 0, n, x, y, a); }
    private void text(String s, int o, int n, int x, int y, int a) {
        int sw = 0; if ((a & (HCENTER | RIGHT)) != 0 || f.isUnderlined()) sw = f.substringWidth(s, o, n);
        if ((a & HCENTER) != 0) x -= sw / 2; else if ((a & RIGHT) != 0) x -= sw;
        if ((a & BASELINE) != 0) y -= f.getBaselinePosition(); else if ((a & BOTTOM) != 0) y -= f.getHeight(); else if ((a & VCENTER) != 0) y -= f.getHeight() / 2;
        nText(s, o, n, x, y); if (f.isBold()) nText(s, o, n, x + 1, y);
        if (f.isUnderlined()) nFill(x, y + f.getBaselinePosition() + 1, sw, 1);
    }
    public void drawImage(Image i, int x, int y, int a) { drawRegion(i, 0, 0, i.w, i.h, 0, x, y, a); }
    public void drawRegion(Image i, int sx, int sy, int sw, int sh, int t, int x, int y, int a) {
        if (t < 0 || t > 7 || sx < 0 || sy < 0 || sw < 0 || sh < 0 || sx + sw > i.w || sy + sh > i.h) throw new IllegalArgumentException();
        int dw = t >= 4 ? sh : sw, dh = t >= 4 ? sw : sh;
        if ((a & HCENTER) != 0) x -= dw / 2; else if ((a & RIGHT) != 0) x -= dw;
        if ((a & VCENTER) != 0) y -= dh / 2; else if ((a & (BOTTOM | BASELINE)) != 0) y -= dh;
        nBlit(i.px, sy * i.w + sx, i.w, sw, sh, t, x, y, (i.alpha ? 1 : 0) | (i.half ? 2 : 0));
    }
    public void drawRGB(int[] d, int off, int scan, int x, int y, int w, int h, boolean alpha) { nBlit(d, off, scan, w, h, 0, x, y, alpha ? 1 : 0); }
    public void jglRead(int[] d, int x, int y, int w, int h) { img.getRGB(d, 0, w, x + tx, y + ty, w, h); }
    public void copyArea(int sx, int sy, int w, int h, int x, int y, int a) { if (w <= 0 || h <= 0) return; drawImage(Image.createImage(img, sx + tx, sy + ty, w, h, 0), x, y, a); }
}
