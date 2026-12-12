package javax.microedition.lcdui;
import java.util.Vector;
import javax.microedition.midlet.MIDlet;
public class Display {
    public static final int LIST_ELEMENT = 1, CHOICE_GROUP_ELEMENT = 2, ALERT = 3, COLOR_BACKGROUND = 0, COLOR_FOREGROUND = 1, COLOR_HIGHLIGHTED_BACKGROUND = 2, COLOR_HIGHLIGHTED_FOREGROUND = 3, COLOR_BORDER = 4, COLOR_HIGHLIGHTED_BORDER = 5;
    private static final Display inst = new Display();
    static Displayable cur; private static Displayable shown;
    private static final Vector serial = new Vector(); static final Object lock = new Object();
    static Image buf = Image.createImage(jgl.Native.screenW(), jgl.Native.screenH());
    private static final Graphics gfx = buf.getGraphics();
    public static Display getDisplay(MIDlet m) { return inst; }
    public static boolean empty() { return cur == null; }
    public Displayable getCurrent() { return cur; }
    public void setCurrent(Displayable d) { if (d == null || d == cur) return; if (d instanceof Alert && ((Alert) d).next == null) ((Alert) d).next = cur; cur = d; d.dirtyAll(); jgl.Native.kick(); }
    public void setCurrent(Alert a, Displayable next) { a.next = next; setCurrent(a); }
    public void setCurrentItem(Item i) {}
    public void callSerially(Runnable r) { serial.addElement(r); jgl.Native.kick(); }
    public boolean isColor() { return true; }
    public int numColors() { return 16777216; }
    public int numAlphaLevels() { return 256; }
    public int getColor(int i) { return i == 0 ? 0xffffff : i == 2 ? 0x2060c0 : i == 3 ? 0xffffff : 0; }
    public int getBorderStyle(boolean b) { return 0; }
    public int getBestImageWidth(int i) { return 24; }
    public int getBestImageHeight(int i) { return 24; }
    public boolean vibrate(int ms) { return false; }
    public boolean flashBacklight(int ms) { return false; }
    public static void event(int type, int a, int b) {
        Displayable d = cur; if (d == null) return;
        if (type <= 3) d.jglKey(type, a); else d.jglPointer(type, a, b);
    }
    public static void tick() {
        Displayable d = cur;
        if (d != shown) { Displayable o = shown; shown = d; if (o != null) o.jglHide(); if (d != null) { d.jglShow(); d.dirtyAll(); } }
        int n = serial.size();
        while (n-- > 0) { Runnable r = (Runnable) serial.elementAt(0); serial.removeElementAt(0); r.run(); }
        if (d != null) { d.jglTick(); paint(); }
    }
    static void paint() {
        synchronized (lock) {
            Displayable d = cur; if (d == null || d.dx1 <= d.dx0) return;
            int x0 = d.dx0, y0 = d.dy0, x1 = d.dx1, y1 = d.dy1; d.dx0 = d.dx1 = 0;
            gfx.reset(); gfx.clip(x0, y0, x1 - x0, y1 - y0);
            try { d.jglPaint(gfx); } catch (RuntimeException e) { jgl.Native.log("paint : " + e); }
            present(d);
        }
    }
    static void present(Displayable d) { gfx.reset(); if (d != null) d.paintCommands(gfx); if (buf.half) jgl.Native.present(buf.px, (buf.w + 1) >> 1, (buf.h + 1) >> 1); else jgl.Native.present(buf.px, buf.w, buf.h); }
    static void flush(Displayable d, Image off, int x, int y, int w, int h) { synchronized (lock) { if (cur != d) return; gfx.reset(); gfx.clip(x, y, w, h); gfx.drawImage(off, 0, 0, 0); present(d); } }
}
