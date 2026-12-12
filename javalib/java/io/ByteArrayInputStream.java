package java.io;
public class ByteArrayInputStream extends InputStream {
    protected byte[] buf; protected int pos, mark, count;
    public ByteArrayInputStream(byte[] b) { this(b, 0, b.length); }
    public ByteArrayInputStream(byte[] b, int o, int n) { buf = b; pos = mark = o; count = Math.min(o + n, b.length); }
    public int read() { return pos < count ? buf[pos++] & 255 : -1; }
    public int read(byte[] b, int o, int n) { if (n == 0) return 0; if (pos >= count) return -1; if (n > count - pos) n = count - pos; System.arraycopy(buf, pos, b, o, n); pos += n; return n; }
    public long skip(long n) { if (n > count - pos) n = count - pos; if (n < 0) n = 0; pos += (int) n; return n; }
    public int available() { return count - pos; }
    public void mark(int n) { mark = pos; }
    public void reset() { pos = mark; }
    public boolean markSupported() { return true; }
}
