package javax.microedition.lcdui;
import java.util.Vector;
public class Form extends Screen {
    private final Vector it = new Vector(); ItemStateListener isl; private int cur = -1;
    public Form(String t) { title = t; } public Form(String t, Item[] a) { title = t; if (a != null) for (int i = 0; i < a.length; i++) append(a[i]); }
    private Item own(Item i) { if (i.form != null && i.form != this) throw new IllegalStateException(); i.form = this; return i; }
    public int append(Item i) { it.addElement(own(i)); if (cur < 0 && i.focus()) cur = it.size() - 1; dirtyAll(); return it.size() - 1; } public int append(String s) { return append(new StringItem(null, s)); } public int append(Image i) { return append(new ImageItem(null, i, 0, null)); }
    public void insert(int at, Item i) { it.insertElementAt(own(i), at); cur = -1; move(1); dirtyAll(); } public void set(int at, Item i) { get(at).form = null; it.setElementAt(own(i), at); dirtyAll(); } public void delete(int i) { get(i).form = null; it.removeElementAt(i); cur = -1; move(1); dirtyAll(); } public void deleteAll() { while (it.size() > 0) delete(it.size() - 1); } public Item get(int i) { return (Item) it.elementAt(i); } public int size() { return it.size(); } public void setItemStateListener(ItemStateListener l) { isl = l; }
    private boolean move(int d) { for (int i = cur + d; i >= 0 && i < it.size(); i += d) if (get(i).focus()) { cur = i; return true; } return false; }
    private int W() { return getWidth() - 8; }
    private int yOf(int n) { int y = 0; for (int i = 0; i < n; i++) y += get(i).total(W()); return y; }
    void key(int t, int k) { if (t == 2) return; if (cur >= 0 && cur < it.size() && get(cur).key(k)) return; int vh = bottom() - top(), th = yOf(it.size()); if (k == -1 || k == -2) { int d = k == -1 ? -1 : 1; if (!move(d)) scroll = Math.max(0, Math.min(Math.max(0, th - vh), scroll + d * 30)); else { int y = yOf(cur); if (y < scroll) scroll = y; if (y + get(cur).total(W()) > scroll + vh) scroll = y + get(cur).total(W()) - vh; } } dirtyAll(); }
    void pointer(int t, int x, int y) { if (t != 4) return; int yy = top() - scroll; for (int i = 0; i < it.size(); i++) { int h = get(i).total(W()); if (y >= yy && y < yy + h && get(i).focus()) { cur = i; get(i).key(-5); dirtyAll(); return; } yy += h; } }
    void jglPaint(Graphics g) { head(g); int y = top() - scroll; for (int i = 0; i < it.size(); i++) { Item m = get(i); m.draw(g, 4, y, W(), i == cur); y += m.total(W()); } bar(g); }
}
