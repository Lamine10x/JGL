package java.lang;
public final class Long extends Number {
    public static final long MIN_VALUE = 0x8000000000000000L, MAX_VALUE = 0x7fffffffffffffffL;
    private final long v;
    public Long(long i) { v = i; }
    public int intValue() { return (int) v; }
    public long longValue() { return v; }
    public float floatValue() { return v; }
    public double doubleValue() { return v; }
    public int hashCode() { return (int) (v ^ v >>> 32); }
    public boolean equals(Object o) { return o instanceof Long && ((Long) o).v == v; }
    public String toString() { return toString(v); }
    public static Long valueOf(long l) { return new Long(l); }
    public static String toString(long i) { return toString(i, 10); }
    public static String toString(long i, int r) {
        char[] b = new char[65]; int p = 65; boolean neg = i < 0; if (!neg) i = -i;
        do { int d = -(int) (i % r); b[--p] = (char) (d < 10 ? '0' + d : 'a' + d - 10); i /= r; } while (i != 0);
        if (neg) b[--p] = '-'; return new String(b, p, 65 - p);
    }
    public static String toHexString(long i) { char[] b = new char[16]; int p = 16; do { int d = (int) i & 15; b[--p] = (char) (d < 10 ? '0' + d : 'a' + d - 10); i >>>= 4; } while (i != 0); return new String(b, p, 16 - p); }
    public static long parseLong(String s) { return parseLong(s, 10); }
    public static long parseLong(String s, int r) {
        if (s == null || s.length() == 0) throw new NumberFormatException(s);
        int i = 0, n = s.length(); boolean neg = false; long x = 0;
        if (s.charAt(0) == '-') { neg = true; i++; } else if (s.charAt(0) == '+') i++;
        if (i >= n) throw new NumberFormatException(s);
        for (; i < n; i++) { int d = Character.digit(s.charAt(i), r); if (d < 0) throw new NumberFormatException(s); x = x * r - d; }
        return neg ? x : -x;
    }
}
