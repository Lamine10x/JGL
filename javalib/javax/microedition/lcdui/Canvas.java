package javax.microedition.lcdui;
public abstract class Canvas extends Displayable {
    public static final int UP = 1, DOWN = 6, LEFT = 2, RIGHT = 5, FIRE = 8, GAME_A = 9, GAME_B = 10, GAME_C = 11, GAME_D = 12;
    public static final int KEY_NUM0 = 48, KEY_NUM1 = 49, KEY_NUM2 = 50, KEY_NUM3 = 51, KEY_NUM4 = 52, KEY_NUM5 = 53, KEY_NUM6 = 54, KEY_NUM7 = 55, KEY_NUM8 = 56, KEY_NUM9 = 57, KEY_STAR = 42, KEY_POUND = 35;
    protected Canvas() {}
    protected abstract void paint(Graphics g);
    protected void keyPressed(int k) {} protected void keyReleased(int k) {} protected void keyRepeated(int k) {}
    protected void pointerPressed(int x, int y) {} protected void pointerReleased(int x, int y) {} protected void pointerDragged(int x, int y) {}
    protected void showNotify() {} protected void hideNotify() {}
    public void setFullScreenMode(boolean b) { full = b; dirtyAll(); }
    public boolean isDoubleBuffered() { return true; }
    public boolean hasPointerEvents() { return true; }
    public boolean hasPointerMotionEvents() { return true; }
    public boolean hasRepeatEvents() { return true; }
    public final void repaint() { dirtyAll(); }
    public final void repaint(int x, int y, int w, int h) { dirty(x, y, w, h); }
    public final void serviceRepaints() { if (isShown()) Display.paint(); }
    public int getGameAction(int k) { switch (k) { case -1: case 50: return UP; case -2: case 56: return DOWN; case -3: case 52: return LEFT; case -4: case 54: return RIGHT; case -5: case 53: return FIRE; case 49: return GAME_A; case 51: return GAME_B; case 55: return GAME_C; case 57: return GAME_D; } return 0; }
    public int getKeyCode(int a) { switch (a) { case UP: return -1; case DOWN: return -2; case LEFT: return -3; case RIGHT: return -4; case FIRE: return -5; case GAME_A: return 49; case GAME_B: return 51; case GAME_C: return 55; case GAME_D: return 57; } throw new IllegalArgumentException(); }
    public String getKeyName(int k) { switch (k) { case -1: return "UP"; case -2: return "DOWN"; case -3: return "LEFT"; case -4: return "RIGHT"; case -5: return "SELECT"; case -6: return "SOFT1"; case -7: return "SOFT2"; } return k > 31 ? String.valueOf((char) k) : "KEY" + k; }
    void jglPaint(Graphics g) { paint(g); }
    void jglShow() { showNotify(); } void jglHide() { hideNotify(); }
    protected boolean jglGameKey(int type, int k) { return false; }
    protected final void jglFlush(Image off, int x, int y, int w, int h) { Display.flush(this, off, x, y, w, h); }
    void key(int type, int k) { if (jglGameKey(type, k)) return; if (type == 1) keyPressed(k); else if (type == 2) keyReleased(k); else keyRepeated(k); }
    void pointer(int type, int x, int y) { if (type == 4) pointerPressed(x, y); else if (type == 5) pointerDragged(x, y); else pointerReleased(x, y); }
}
