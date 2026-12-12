package javax.microedition.lcdui;
import java.util.Vector;
class Items { // donnees communes a List et ChoiceGroup
    final Vector s = new Vector(), im = new Vector(), on = new Vector(); final int type;
    Items(int t, String[] a, Image[] i) { type = t; if (a != null) for (int k = 0; k < a.length; k++) add(k, a[k], i == null ? null : i[k]); }
    void add(int at, String t, Image i) { if (t == null) throw new NullPointerException(); s.insertElementAt(t, at); im.insertElementAt(i, at); on.insertElementAt(type != 2 && s.size() == 1 ? Boolean.TRUE : Boolean.FALSE, at); }
    void del(int i) { boolean w = sel(i); s.removeElementAt(i); im.removeElementAt(i); on.removeElementAt(i); if (w && type != 2 && s.size() > 0) set(Math.min(i, s.size() - 1), true); }
    boolean sel(int i) { return ((Boolean) on.elementAt(i)).booleanValue(); }
    void set(int i, boolean b) { if (type == 2) on.setElementAt(Boolean.valueOf(b), i); else if (b) for (int k = 0; k < on.size(); k++) on.setElementAt(Boolean.valueOf(k == i), k); }
    int idx() { if (type == 2) return -1; for (int k = 0; k < on.size(); k++) if (sel(k)) return k; return -1; }
    int flags(boolean[] b) { int n = 0; for (int k = 0; k < b.length; k++) { b[k] = k < on.size() && sel(k); if (b[k]) n++; } return n; }
    void flags2(boolean[] b) { for (int k = 0; k < on.size() && k < b.length; k++) if (type == 2 || b[k]) set(k, b[k]); }
    int rowH() { return Screen.F.getHeight() + 4; }
    int h(int i) { Image m = (Image) im.elementAt(i); return m == null ? rowH() : Math.max(rowH(), m.h + 2); }
    void row(Graphics g, int i, int x, int y, int w, boolean focus) {
        int h = h(i); if (focus) { g.setColor(0x2f74c0); g.fillRect(x, y, w, h); } g.setColor(focus ? 0xffffff : 0); x += 4;
        if (type != 3) { int cy = y + h / 2; if (type == 2) { g.drawRect(x, cy - 4, 8, 8); if (sel(i)) g.fillRect(x + 2, cy - 2, 5, 5); } else { g.drawArc(x, cy - 4, 8, 8, 0, 360); if (sel(i)) g.fillArc(x + 2, cy - 2, 5, 5, 0, 360); } x += 14; }
        Image m = (Image) im.elementAt(i); if (m != null) { g.drawImage(m, x, y + h / 2, 6); x += m.w + 4; } g.drawString((String) s.elementAt(i), x, y + (h - Screen.F.getHeight()) / 2, 0);
    }
}
