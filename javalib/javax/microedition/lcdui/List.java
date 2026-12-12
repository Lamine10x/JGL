package javax.microedition.lcdui;
public class List extends Screen implements Choice {
    public static final Command SELECT_COMMAND = new Command("", Command.SCREEN, 0); private final Items it; private int cur; private Command sc = SELECT_COMMAND;
    public List(String t, int type) { this(t, type, new String[0], null); }
    public List(String t, int type, String[] s, Image[] i) { title = t; it = new Items(type, s, i); }
    public int size() { return it.s.size(); } public String getString(int i) { return (String) it.s.elementAt(i); } public Image getImage(int i) { return (Image) it.im.elementAt(i); }
    public int append(String s, Image i) { it.add(size(), s, i); dirtyAll(); return size() - 1; } public void insert(int at, String s, Image i) { it.add(at, s, i); dirtyAll(); }
    public void delete(int i) { it.del(i); if (cur >= size()) cur = Math.max(0, size() - 1); dirtyAll(); } public void deleteAll() { while (size() > 0) it.del(size() - 1); cur = 0; dirtyAll(); }
    public void set(int at, String s, Image i) { it.s.setElementAt(s, at); it.im.setElementAt(i, at); dirtyAll(); }
    public boolean isSelected(int i) { return it.type == 3 ? i == cur : it.sel(i); } public int getSelectedIndex() { return it.type == 3 ? size() == 0 ? -1 : cur : it.idx(); } public int getSelectedFlags(boolean[] b) { return it.flags(b); }
    public void setSelectedIndex(int i, boolean b) { if (it.type == 3) cur = i; else it.set(i, b); dirtyAll(); } public void setSelectedFlags(boolean[] b) { it.flags2(b); dirtyAll(); }
    public void setFitPolicy(int p) {} public int getFitPolicy() { return 0; } public void setFont(int i, Font f) {} public Font getFont(int i) { return F; } public void setSelectCommand(Command c) { sc = c; }
    public void removeCommand(Command c) { if (c == sc) sc = null; super.removeCommand(c); }
    void key(int t, int k) { if (t == 2 || size() == 0) return; if (k == -1 || k == '2') cur = (cur + size() - 1) % size(); else if (k == -2 || k == '8') cur = (cur + 1) % size(); else if ((k == -5 || k == '5') && t == 1) { if (it.type == 3) { if (sc != null) fire(sc); } else it.set(cur, it.type != 2 || !it.sel(cur)); } dirtyAll(); }
    void pointer(int t, int x, int y) { if (t != 4) return; int yy = top() - scroll; for (int i = 0; i < size(); yy += it.h(i++)) if (y >= yy && y < yy + it.h(i) && y >= top()) { cur = i; key(1, -5); return; } }
    void jglPaint(Graphics g) { head(g); int y = 0; for (int i = 0; i < cur; i++) y += it.h(i); int vh = bottom() - top(); if (size() > 0) { if (y < scroll) scroll = y; if (y + it.h(cur) > scroll + vh) scroll = y + it.h(cur) - vh; } y = top() - scroll; for (int i = 0; i < size(); y += it.h(i++)) it.row(g, i, 0, y, getWidth(), i == cur); bar(g); }
}
