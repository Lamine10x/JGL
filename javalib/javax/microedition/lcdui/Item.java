package javax.microedition.lcdui;
public abstract class Item {
    public static final int LAYOUT_DEFAULT = 0, LAYOUT_LEFT = 1, LAYOUT_RIGHT = 2, LAYOUT_CENTER = 3, LAYOUT_TOP = 16, LAYOUT_BOTTOM = 32, LAYOUT_VCENTER = 48, LAYOUT_NEWLINE_BEFORE = 256, LAYOUT_NEWLINE_AFTER = 512, LAYOUT_SHRINK = 1024, LAYOUT_EXPAND = 2048, LAYOUT_VSHRINK = 4096, LAYOUT_VEXPAND = 8192, LAYOUT_2 = 16384, PLAIN = 0, HYPERLINK = 1, BUTTON = 2;
    String label; Form form; int layout; Command def; ItemCommandListener icl;
    public String getLabel() { return label; } public void setLabel(String s) { label = s; upd(); } public int getLayout() { return layout; } public void setLayout(int l) { layout = l; }
    public void addCommand(Command c) { if (def == null) def = c; } public void removeCommand(Command c) { if (def == c) def = null; } public void setDefaultCommand(Command c) { def = c; } public void setItemCommandListener(ItemCommandListener l) { icl = l; }
    public int getMinimumWidth() { return 0; } public int getMinimumHeight() { return 0; } public int getPreferredWidth() { return 0; } public int getPreferredHeight() { return 0; } public void setPreferredSize(int w, int h) {} public void notifyStateChanged() { changed(); }
    void upd() { if (form != null) form.dirtyAll(); } void changed() { upd(); if (form != null && form.isl != null) form.isl.itemStateChanged(this); }
    int labelH(int w) { return label == null || label.length() == 0 ? 0 : Screen.wrap(label, Screen.F, w).size() * Screen.F.getHeight(); }
    int total(int w) { return labelH(w) + bodyH(w) + 4; }
    void draw(Graphics g, int x, int y, int w, boolean f) { if (f) { g.setColor(0xd5e4f5); g.fillRect(0, y, w + x * 2, total(w)); } g.setFont(Screen.F); g.setColor(0x24476b); int lh = labelH(w); if (lh > 0) Screen.lines(g, Screen.wrap(label, Screen.F, w), x, y + 1); g.setColor(0); body(g, x, y + 1 + lh, w, f); }
    abstract int bodyH(int w); abstract void body(Graphics g, int x, int y, int w, boolean f); boolean focus() { return def != null; } boolean key(int k) { if (k == -5 && def != null && icl != null) { icl.commandAction(def, this); return true; } return false; }
}
