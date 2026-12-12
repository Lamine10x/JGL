package javax.microedition.lcdui;
public final class Font {
    public static final int STYLE_PLAIN = 0, STYLE_BOLD = 1, STYLE_ITALIC = 2, STYLE_UNDERLINED = 4, SIZE_SMALL = 8, SIZE_MEDIUM = 0, SIZE_LARGE = 16, FACE_SYSTEM = 0, FACE_MONOSPACE = 32, FACE_PROPORTIONAL = 64, FONT_STATIC_TEXT = 0, FONT_INPUT_TEXT = 1;
    final int id, face, style, size; private static Font def;
    private Font(int f, int s, int z) { face = f; style = s; size = z; id = z == SIZE_SMALL ? 0 : z == SIZE_LARGE ? 2 : 1; }
    static native int width(String s, int o, int n, int f);
    static native int height(int f);
    static native int base(int f);
    public static Font getDefaultFont() { if (def == null) def = new Font(0, 0, 0); return def; }
    public static Font getFont(int f, int s, int z) { return new Font(f, s, z); }
    public static Font getFont(int i) { return getDefaultFont(); }
    public int getHeight() { return height(id); }
    public int getBaselinePosition() { return base(id); }
    public int getFace() { return face; } public int getStyle() { return style; } public int getSize() { return size; }
    public boolean isPlain() { return style == 0; } public boolean isBold() { return (style & 1) != 0; } public boolean isItalic() { return (style & 2) != 0; } public boolean isUnderlined() { return (style & 4) != 0; }
    public int stringWidth(String s) { return width(s, 0, s.length(), id); }
    public int substringWidth(String s, int o, int n) { return width(s, o, n, id); }
    public int charWidth(char c) { return stringWidth(String.valueOf(c)); }
    public int charsWidth(char[] c, int o, int n) { return stringWidth(new String(c, o, n)); }
}
