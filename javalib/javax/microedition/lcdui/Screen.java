package javax.microedition.lcdui;
import java.util.Vector;
public abstract class Screen extends Displayable {
    static final Font F = Font.getDefaultFont(); int scroll;
    void head(Graphics g) { g.setColor(0xf0f2f5); g.fillRect(0, 0, getWidth(), getHeight()); }
    void bar(Graphics g) { int h = top(); g.setColor(0x24476b); g.fillRect(0, 0, getWidth(), h); g.setColor(0xffffff); g.setFont(F); if (title != null) g.drawString(title, getWidth() / 2, 2, 17); }
    int top() { return F.getHeight() + 4; }
    int bottom() { return getHeight() - (cmds.size() > 0 ? 16 : 0); }
    static Vector wrap(String s, Font f, int w) {
        Vector v = new Vector(); if (s == null) return v; int a = 0, sp = -1;
        for (int i = 0; i <= s.length(); i++) {
            if (i == s.length() || s.charAt(i) == '\n') { v.addElement(s.substring(a, i)); a = i + 1; sp = -1; continue; }
            if (s.charAt(i) == ' ') sp = i;
            if (i > a && f.substringWidth(s, a, i + 1 - a) > w) { if (sp > a) { v.addElement(s.substring(a, sp)); a = sp + 1; } else { v.addElement(s.substring(a, i)); a = i; } sp = -1; }
        }
        return v;
    }
    static int lines(Graphics g, Vector v, int x, int y) { for (int i = 0; i < v.size(); i++, y += F.getHeight()) if (g != null) g.drawString((String) v.elementAt(i), x, y, 0); return y; }
}
