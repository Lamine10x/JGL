package java.lang;
public final class Integer extends Number {
    public static final int MIN_VALUE = 0x80000000, MAX_VALUE = 0x7fffffff;
    private final int v;
    public Integer(int i) { v = i; }
    public int intValue() { return v; }
    public long longValue() { return v; }
    public float floatValue() { return v; }
    public double doubleValue() { return v; }
    public int hashCode() { return v; }
    public boolean equals(Object o) { return o instanceof Integer && ((Integer) o).v == v; }
    public String toString() { return toString(v); }
    public static Integer valueOf(int i) { return new Integer(i); }
    public static Integer valueOf(String s) { return new Integer(parseInt(s)); }
    public static Integer valueOf(String s, int r) { return new Integer(parseInt(s, r)); }
    public static String toString(int i) { return toString(i, 10); }
    public static String toString(int i, int r) {
        if (r < 2 || r > 36) r = 10;
        char[] b = new char[33]; int p = 33; boolean neg = i < 0; if (!neg) i = -i;
        do { int d = -(i % r); b[--p] = (char) (d < 10 ? '0' + d : 'a' + d - 10); i /= r; } while (i != 0);
        if (neg) b[--p] = '-'; return new String(b, p, 33 - p);
    }
    private static String un(int i, int sh) { char[] b = new char[32]; int p = 32, m = (1 << sh) - 1; do { int d = i & m; b[--p] = (char) (d < 10 ? '0' + d : 'a' + d - 10); i >>>= sh; } while (i != 0); return new String(b, p, 32 - p); }
    public static String toHexString(int i) { return un(i, 4); }
    public static String toOctalString(int i) { return un(i, 3); }
    public static String toBinaryString(int i) { return un(i, 1); }
    public static int parseInt(String s) { return parseInt(s, 10); }
    public static int parseInt(String s, int r) { long l = Long.parseLong(s, r); if (l < MIN_VALUE || l > MAX_VALUE) throw new NumberFormatException(s); return (int) l; }
}
