package javax.microedition.lcdui;
public class Alert extends Screen {
    public static final int FOREVER = -2; public static final Command DISMISS_COMMAND = new Command("OK", Command.OK, 0);
    Displayable next; private String text; private Image img; private AlertType type; private int tmo = 2500; private long end;
    public Alert(String t) { this(t, null, null, null); }
    public Alert(String t, String s, Image i, AlertType y) { title = t; text = s; img = i; type = y; cmds.addElement(DISMISS_COMMAND); cl = new CommandListener() { public void commandAction(Command c, Displayable d) { dismiss(); } }; }
    void dismiss() { if (Display.cur == this && next != null) { Displayable n = next; next = null; Display.cur = n; n.dirtyAll(); } }
    public void addCommand(Command c) { cmds.removeElement(DISMISS_COMMAND); super.addCommand(c); }
    public void setCommandListener(CommandListener l) { if (l != null) cl = l; }
    public void setTimeout(int t) { tmo = t; } public int getTimeout() { return tmo; } public int getDefaultTimeout() { return FOREVER; }
    public void setString(String s) { text = s; dirtyAll(); } public String getString() { return text; }
    public void setImage(Image i) { img = i; } public Image getImage() { return img; } public void setType(AlertType t) { type = t; } public AlertType getType() { return type; } public void setIndicator(Gauge g) {} public Gauge getIndicator() { return null; }
    void jglShow() { end = tmo == FOREVER || cmds.size() > 1 || cmds.size() == 1 && cmds.elementAt(0) != DISMISS_COMMAND ? 0 : System.currentTimeMillis() + tmo; }
    void jglTick() { if (end != 0 && System.currentTimeMillis() > end) { end = 0; dismiss(); } }
    void key(int t, int k) { if (t == 1 && k == -5 && cmds.size() == 1) fire((Command) cmds.elementAt(0)); }
    void jglPaint(Graphics g) { head(g); bar(g); int y = top() + 6; if (img != null) { g.drawImage(img, getWidth() / 2, y, 17); y += img.h + 4; } g.setColor(0); lines(g, wrap(text, F, getWidth() - 10), 5, y); }
}
