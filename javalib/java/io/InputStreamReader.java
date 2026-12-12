package java.io;
public class InputStreamReader extends Reader {
    private InputStream in; private boolean utf;
    public InputStreamReader(InputStream i) { in = i; }
    public InputStreamReader(InputStream i, String enc) throws UnsupportedEncodingException { in = i; utf = enc.toUpperCase().startsWith("UTF"); }
    public int read() throws IOException { int c = in.read(); if (!utf || c < 0xc0) return c; if (c >= 0xe0) { int d = in.read() & 63; return (c & 15) << 12 | d << 6 | (in.read() & 63); } return (c & 31) << 6 | (in.read() & 63); }
    public int read(char[] c, int o, int n) throws IOException { int i = 0; for (; i < n; i++) { int x = read(); if (x < 0) break; c[o + i] = (char) x; } return i == 0 && n > 0 ? -1 : i; }
    public void close() throws IOException { in.close(); }
}
