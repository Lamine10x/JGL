package java.io;
public abstract class InputStream {
    public abstract int read() throws IOException;
    public int read(byte[] b) throws IOException { return read(b, 0, b.length); }
    public int read(byte[] b, int o, int n) throws IOException { if (n == 0) return 0; int i = 0; for (; i < n; i++) { int c = read(); if (c < 0) break; b[o + i] = (byte) c; } return i == 0 ? -1 : i; }
    public long skip(long n) throws IOException { long k = 0; while (k < n && read() >= 0) k++; return k; }
    public int available() throws IOException { return 0; }
    public void close() throws IOException {}
    public void mark(int n) {}
    public void reset() throws IOException { throw new IOException(); }
    public boolean markSupported() { return false; }
}
