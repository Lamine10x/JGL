package javax.microedition.lcdui.game;
import javax.microedition.lcdui.*;
public abstract class GameCanvas extends Canvas {
    public static final int UP_PRESSED = 2, LEFT_PRESSED = 4, RIGHT_PRESSED = 32, DOWN_PRESSED = 64, FIRE_PRESSED = 256, GAME_A_PRESSED = 512, GAME_B_PRESSED = 1024, GAME_C_PRESSED = 2048, GAME_D_PRESSED = 4096;
    private final Image off; private int down, latched; private final boolean suppress;
    protected GameCanvas(boolean s) { suppress = s; off = Image.createImage(getWidth(), getHeight()); }
    protected Graphics getGraphics() { return off.getGraphics(); }
    public int getKeyStates() { int r = down | latched; latched = 0; return r; }
    public void paint(Graphics g) { g.drawImage(off, 0, 0, 0); }
    public void flushGraphics() { jglFlush(off, 0, 0, getWidth(), getHeight()); }
    public void flushGraphics(int x, int y, int w, int h) { jglFlush(off, x, y, w, h); }
    protected boolean jglGameKey(int type, int k) { int a = getGameAction(k); if (a != 0) { if (type == 2) down &= ~(1 << a); else { down |= 1 << a; latched |= 1 << a; } } return suppress && a != 0; }
}
