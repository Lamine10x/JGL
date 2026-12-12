package javax.microedition.lcdui;
public class Spacer extends Item { private int h; public Spacer(int w, int h) { this.h = h; } public void setMinimumSize(int w, int h) { this.h = h; } int bodyH(int w) { return h; } void body(Graphics g, int x, int y, int w, boolean f) {} }
