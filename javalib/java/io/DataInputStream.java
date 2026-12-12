package java.io;
public class DataInputStream extends InputStream implements DataInput {
    protected InputStream in;
    public DataInputStream(InputStream i) { in = i; }
    public int read() throws IOException { return in.read(); }
    public int read(byte[] b, int o, int n) throws IOException { return in.read(b, o, n); }
    public long skip(long n) throws IOException { return in.skip(n); }
    public int available() throws IOException { return in.available(); }
    public void close() throws IOException { in.close(); }
    public void mark(int n) { in.mark(n); }
    public void reset() throws IOException { in.reset(); }
    public boolean markSupported() { return in.markSupported(); }
    public void readFully(byte[] b) throws IOException { readFully(b, 0, b.length); }
    public void readFully(byte[] b, int o, int n) throws IOException { while (n > 0) { int k = in.read(b, o, n); if (k < 0) throw new EOFException(); o += k; n -= k; } }
    public int skipBytes(int n) throws IOException { return (int) in.skip(n); }
    public int readUnsignedByte() throws IOException { int c = in.read(); if (c < 0) throw new EOFException(); return c; }
    public boolean readBoolean() throws IOException { return readUnsignedByte() != 0; }
    public byte readByte() throws IOException { return (byte) readUnsignedByte(); }
    public int readUnsignedShort() throws IOException { int a = readUnsignedByte(); return a << 8 | readUnsignedByte(); }
    public short readShort() throws IOException { return (short) readUnsignedShort(); }
    public char readChar() throws IOException { return (char) readUnsignedShort(); }
    public int readInt() throws IOException { int a = readUnsignedShort(); return a << 16 | readUnsignedShort(); }
    public long readLong() throws IOException { long a = readInt(); return a << 32 | (readInt() & 0xffffffffL); }
    public float readFloat() throws IOException { return Float.intBitsToFloat(readInt()); }
    public double readDouble() throws IOException { return Double.longBitsToDouble(readLong()); }
    public String readUTF() throws IOException { return readUTF(this); }
    public static String readUTF(DataInput d) throws IOException { int n = d.readUnsignedShort(); byte[] b = new byte[n]; d.readFully(b); char[] c = new char[n]; int k = 0, i = 0; while (i < n) { int x = b[i++] & 255; if (x >= 0xe0) { if (i + 1 >= n) throw new UTFDataFormatException(); x = (x & 15) << 12 | (b[i] & 63) << 6 | (b[i + 1] & 63); i += 2; } else if (x >= 0xc0) { if (i >= n) throw new UTFDataFormatException(); x = (x & 31) << 6 | (b[i++] & 63); } c[k++] = (char) x; } return new String(c, 0, k); }
}
