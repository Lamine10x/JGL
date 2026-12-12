package java.io;
public class ByteArrayOutputStream extends OutputStream {
    protected byte[] buf; protected int count;
    public ByteArrayOutputStream() { this(32); }
    public ByteArrayOutputStream(int n) { buf = new byte[n < 8 ? 8 : n]; }
    private void need(int n) { if (n > buf.length) { byte[] b = new byte[Math.max(n, buf.length * 2)]; System.arraycopy(buf, 0, b, 0, count); buf = b; } }
    public void write(int b) { need(count + 1); buf[count++] = (byte) b; }
    public void write(byte[] b, int o, int n) { need(count + n); System.arraycopy(b, o, buf, count, n); count += n; }
    public byte[] toByteArray() { byte[] b = new byte[count]; System.arraycopy(buf, 0, b, 0, count); return b; }
    public int size() { return count; }
    public void reset() { count = 0; }
    public String toString() { return new String(buf, 0, count); }
}
