package java.lang;
public final class Short extends Number {
    public static final short MIN_VALUE = -32768, MAX_VALUE = 32767; private final short v;
    public Short(short s) { v = s; }
    public int intValue() { return v; } public long longValue() { return v; } public float floatValue() { return v; } public double doubleValue() { return v; }
    public short shortValue() { return v; }
    public int hashCode() { return v; } public boolean equals(Object o) { return o instanceof Short && ((Short) o).v == v; } public String toString() { return Integer.toString(v); }
    public static Short valueOf(short s) { return new Short(s); }
    public static short parseShort(String s) { return parseShort(s, 10); }
    public static short parseShort(String s, int r) { int i = Integer.parseInt(s, r); if ((short) i != i) throw new NumberFormatException(s); return (short) i; }
}
