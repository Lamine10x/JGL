package javax.microedition.lcdui;
import java.util.Vector;
public abstract class Displayable {
    int dx0, dy0, dx1, dy1; String title; Ticker ticker; final Vector cmds = new Vector(); CommandListener cl; boolean full; private boolean menu; private int sel;
    public int getWidth() { return Display.buf.w; }
    public int getHeight() { return Display.buf.h; }
    public boolean isShown() { return Display.cur == this; }
    public String getTitle() { return title; }
    public void setTitle(String s) { title = s; dirtyAll(); }
    public void setTicker(Ticker t) { ticker = t; }
    public Ticker getTicker() { return ticker; }
    protected void sizeChanged(int w, int h) {}
    public void addCommand(Command c) { if (c == null) throw new NullPointerException(); if (!cmds.contains(c)) { int i = 0; while (i < cmds.size() && ((Command) cmds.elementAt(i)).pr <= c.pr) i++; cmds.insertElementAt(c, i); dirtyAll(); } }
    public void removeCommand(Command c) { cmds.removeElement(c); dirtyAll(); }
    public void setCommandListener(CommandListener l) { cl = l; }
    void dirtyAll() { dirty(0, 0, getWidth(), getHeight()); }
    void dirty(int x, int y, int w, int h) {
        if (w <= 0 || h <= 0) return;
        synchronized (Display.lock) {
            int x1 = Math.min(x + w, getWidth()), y1 = Math.min(y + h, getHeight()); if (x < 0) x = 0; if (y < 0) y = 0;
            if (x1 > x && y1 > y) { if (dx1 <= dx0) { dx0 = x; dy0 = y; dx1 = x1; dy1 = y1; } else { dx0 = Math.min(dx0, x); dy0 = Math.min(dy0, y); dx1 = Math.max(dx1, x1); dy1 = Math.max(dy1, y1); } }
        }
        jgl.Native.kick();
    }
    abstract void jglPaint(Graphics g);
    void jglShow() {} void jglHide() {} void jglTick() {}
    void key(int type, int k) {} void pointer(int type, int x, int y) {}
    void fire(Command c) { if (cl != null) cl.commandAction(c, this); }
    // Commande a droite = retour/annuler/quitter ; a gauche = la seule autre, ou un menu
    private Command right() { for (int i = 0; i < cmds.size(); i++) { Command c = (Command) cmds.elementAt(i); if (c.t == Command.BACK || c.t == Command.CANCEL || c.t == Command.EXIT || c.t == Command.STOP) return c; } return null; }
    private Vector left() { Vector v = new Vector(); Command r = right(); for (int i = 0; i < cmds.size(); i++) if (cmds.elementAt(i) != r) v.addElement(cmds.elementAt(i)); return v; }
    final void jglKey(int type, int k) {
        if (menu) {
            if (type == 2) return; Vector l = left();
            if (k == -1) sel = (sel + l.size() - 1) % l.size(); else if (k == -2) sel = (sel + 1) % l.size();
            else if (type == 1) { menu = false; if ((k == -5 || k == -6) && sel < l.size()) { dirtyAll(); fire((Command) l.elementAt(sel)); return; } }
            dirtyAll(); return;
        }
        if ((k == -6 || k == -7) && cmds.size() > 0 && cl != null) {
            if (type != 1) return;
            if (k == -7) { Command r = right(); if (r != null) fire(r); return; }
            Vector l = left(); if (l.size() == 1) fire((Command) l.elementAt(0)); else if (l.size() > 1) { menu = true; sel = 0; dirtyAll(); }
            return;
        }
        key(type, k);
    }
    final void jglPointer(int type, int x, int y) { if (!menu) pointer(type, x, y); }
    void paintCommands(Graphics g) {
        if (full && !menu || cmds.size() == 0) return;
        Font f = Font.getFont(0, 0, Font.SIZE_SMALL); g.setFont(f); int h = f.getHeight() + 2, W = getWidth(), H = getHeight();
        if (cl == null) return;
        Command r = right(); Vector l = left(); int n = l.size();
        g.setColor(0x202a38); g.fillRect(0, H - h, W, h); g.setColor(0xffffff);
        if (n > 0) g.drawString(n == 1 ? ((Command) l.elementAt(0)).l : "Menu", 3, H - h + 1, 0);
        if (r != null) g.drawString(r.l, W - 3, H - h + 1, Graphics.TOP | Graphics.RIGHT);
        if (menu) {
            int mw = 60; for (int i = 0; i < n; i++) mw = Math.max(mw, f.stringWidth(((Command) l.elementAt(i)).l) + 10);
            int y = H - h - n * h; g.setColor(0xf4f4f4); g.fillRect(0, y - 2, mw + 2, n * h + 2); g.setColor(0x202a38); g.drawRect(0, y - 2, mw + 2, n * h + 2);
            for (int i = 0; i < n; i++) { if (i == sel) { g.setColor(0x2060c0); g.fillRect(1, y + i * h, mw, h); } g.setColor(i == sel ? 0xffffff : 0); g.drawString(((Command) l.elementAt(i)).l, 5, y + i * h + 1, 0); }
        }
    }
}
