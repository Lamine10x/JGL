package javax.microedition.lcdui.game;
import javax.microedition.lcdui.Graphics;
public abstract class Layer { int x, y, w, h; boolean vis = true; Layer() {} public void setPosition(int a, int b) { x = a; y = b; } public void move(int a, int b) { x += a; y += b; } public final int getX() { return x; } public final int getY() { return y; } public final int getWidth() { return w; } public final int getHeight() { return h; } public void setVisible(boolean v) { vis = v; } public final boolean isVisible() { return vis; } public abstract void paint(Graphics g); }
