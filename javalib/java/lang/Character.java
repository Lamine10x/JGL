package java.lang;
public final class Character {
    public static final int MIN_RADIX = 2, MAX_RADIX = 36; public static final char MIN_VALUE = 0, MAX_VALUE = 0xffff; private final char v;
    public Character(char c) { v = c; } public char charValue() { return v; } public static Character valueOf(char c) { return new Character(c); }
    public int hashCode() { return v; } public boolean equals(Object o) { return o instanceof Character && ((Character) o).v == v; } public String toString() { return String.valueOf(v); }
    public static boolean isDigit(char c) { return c >= '0' && c <= '9'; }
    public static boolean isLowerCase(char c) { return toUpperCase(c) != c; }
    public static boolean isUpperCase(char c) { return toLowerCase(c) != c; }
    public static boolean isLetter(char c) { return isLowerCase(c) || isUpperCase(c); }
    public static boolean isLetterOrDigit(char c) { return isLetter(c) || isDigit(c); }
    public static boolean isWhitespace(char c) { return c == ' ' || (c >= 9 && c <= 13); }
    public static boolean isSpace(char c) { return isWhitespace(c); }
    public static char toLowerCase(char c) { if (c >= 'A' && c <= 'Z' || c >= 192 && c <= 222 && c != 215 || c >= 0x410 && c <= 0x42f) return (char) (c + 32); if (c >= 0x400 && c <= 0x40f) return (char) (c + 80); return c; }
    public static char toUpperCase(char c) { if (c >= 'a' && c <= 'z' || c >= 224 && c <= 254 && c != 247 || c >= 0x430 && c <= 0x44f) return (char) (c - 32); if (c >= 0x450 && c <= 0x45f) return (char) (c - 80); return c; }
    public static int digit(char c, int r) { int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : c >= 'A' && c <= 'Z' ? c - 'A' + 10 : -1; return d < r ? d : -1; }
    public static char forDigit(int d, int r) { return d < 0 || d >= r ? 0 : (char) (d < 10 ? '0' + d : 'a' + d - 10); }
}
