package java.lang;
public final class Double extends Number {
    public static final double POSITIVE_INFINITY = 1d / 0d, NEGATIVE_INFINITY = -1d / 0d, NaN = 0d / 0d, MAX_VALUE = 1.7976931348623157e308, MIN_VALUE = 4.9e-324;
    private final double v;
    public Double(double f) { v = f; }
    public int intValue() { return (int) v; } public long longValue() { return (long) v; } public float floatValue() { return (float) v; } public double doubleValue() { return v; }
    public boolean isNaN() { return v != v; } public static boolean isNaN(double f) { return f != f; } public static boolean isInfinite(double f) { return f == POSITIVE_INFINITY || f == NEGATIVE_INFINITY; } public boolean isInfinite() { return isInfinite(v); }
    static native String str(double d, boolean isFloat);
    public static native double parseDouble(String s);
    public static native long doubleToLongBits(double d);
    public static native double longBitsToDouble(long l);
    public int hashCode() { long l = doubleToLongBits(v); return (int) (l ^ l >>> 32); } public boolean equals(Object o) { return o instanceof Double && doubleToLongBits(((Double) o).v) == doubleToLongBits(v); }
    public static Double valueOf(String s) { return new Double(parseDouble(s)); } public static Double valueOf(double s) { return new Double(s); }
    public String toString() { return toString(v); } public static String toString(double f) { return str(f, false); }
}
