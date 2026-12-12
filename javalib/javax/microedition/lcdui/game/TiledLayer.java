package javax.microedition.lcdui.game;
import javax.microedition.lcdui.*;
public class TiledLayer extends Layer {
    private final int cols, rows; private int tw, th, n, per; private Image img; private final int[][] c; private int[] anim = new int[0];
    public TiledLayer(int cols, int rows, Image i, int tw, int th) { if (cols < 1 || rows < 1) throw new IllegalArgumentException(); this.cols = cols; this.rows = rows; c = new int[rows][cols]; setStaticTileSet(i, tw, th); }
    public void setStaticTileSet(Image i, int tw, int th) { if (tw < 1 || th < 1 || i.getWidth() % tw != 0 || i.getHeight() % th != 0) throw new IllegalArgumentException(); img = i; this.tw = tw; this.th = th; per = i.getWidth() / tw; n = per * (i.getHeight() / th); w = cols * tw; h = rows * th; }
    public int createAnimatedTile(int s) { if (s < 0 || s > n) throw new IndexOutOfBoundsException(); int[] a = new int[anim.length + 1]; System.arraycopy(anim, 0, a, 0, anim.length); a[anim.length] = s; anim = a; return -a.length; }
    public void setAnimatedTile(int a, int s) { anim[-a - 1] = s; } public int getAnimatedTile(int a) { return anim[-a - 1]; }
    public void setCell(int x, int y, int t) { if (t > n || t < -anim.length) throw new IndexOutOfBoundsException(); c[y][x] = t; } public int getCell(int x, int y) { return c[y][x]; } public void fillCells(int x, int y, int w, int h, int t) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) setCell(x + i, y + j, t); }
    public final int getCellWidth() { return tw; } public final int getCellHeight() { return th; } public final int getColumns() { return cols; } public final int getRows() { return rows; }
    int solid(int x, int y) { return c[y][x]; }
    public final void paint(Graphics g) {
        int x0 = Math.max(0, (g.getClipX() - x) / tw), y0 = Math.max(0, (g.getClipY() - y) / th), x1 = Math.min(cols, (g.getClipX() + g.getClipWidth() - x + tw - 1) / tw), y1 = Math.min(rows, (g.getClipY() + g.getClipHeight() - y + th - 1) / th);
        for (int j = y0; j < y1; j++) { int[] r = c[j]; for (int i = x0; i < x1; i++) { int t = r[i]; if (t < 0) t = anim[-t - 1]; if (t > 0) { t--; g.drawRegion(img, t % per * tw, t / per * th, tw, th, 0, x + i * tw, y + j * th, 0); } } }
    }
}
