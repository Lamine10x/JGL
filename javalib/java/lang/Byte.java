package java.lang;
public final class Byte extends Number {
    public static final byte MIN_VALUE = -128, MAX_VALUE = 127; private final byte v;
    public Byte(byte s) { v = s; }
    public int intValue() { return v; } public long longValue() { return v; } public float floatValue() { return v; } public double doubleValue() { return v; }
    public byte byteValue() { return v; }
    public int hashCode() { return v; } public boolean equals(Object o) { return o instanceof Byte && ((Byte) o).v == v; } public String toString() { return Integer.toString(v); }
    public static Byte valueOf(byte s) { return new Byte(s); }
    public static byte parseByte(String s) { return parseByte(s, 10); }
    public static byte parseByte(String s, int r) { int i = Integer.parseInt(s, r); if ((byte) i != i) throw new NumberFormatException(s); return (byte) i; }
}
