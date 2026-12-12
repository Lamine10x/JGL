package java.lang;
public final class Float extends Number {
    public static final float POSITIVE_INFINITY = 1f / 0f, NEGATIVE_INFINITY = -1f / 0f, NaN = 0f / 0f, MAX_VALUE = 3.4028235e38f, MIN_VALUE = 1.4e-45f;
    private final float v;
    public Float(float f) { v = f; } public Float(double f) { v = (float) f; }
    public int intValue() { return (int) v; } public long longValue() { return (long) v; } public float floatValue() { return v; } public double doubleValue() { return v; }
    public boolean isNaN() { return v != v; } public static boolean isNaN(float f) { return f != f; } public static boolean isInfinite(float f) { return f == POSITIVE_INFINITY || f == NEGATIVE_INFINITY; } public boolean isInfinite() { return isInfinite(v); }
    public static native int floatToIntBits(float f);
    public static native float intBitsToFloat(int i);
    public int hashCode() { return floatToIntBits(v); } public boolean equals(Object o) { return o instanceof Float && floatToIntBits(((Float) o).v) == floatToIntBits(v); }
    public static Float valueOf(String s) { return new Float(parseFloat(s)); } public static Float valueOf(float s) { return new Float(s); }
    public static float parseFloat(String s) { return (float) Double.parseDouble(s); }
    public String toString() { return toString(v); } public static String toString(float f) { return Double.str(f, true); }
}
