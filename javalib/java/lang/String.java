package java.lang;
public final class String implements CharSequence, Comparable {
    private char[] v; private int off, cnt; // ordre connu de la VM
    public String() { v = new char[0]; }
    public String(String s) { v = s.v; off = s.off; cnt = s.cnt; }
    public String(char[] c) { this(c, 0, c.length); }
    public String(char[] c, int o, int n) { if (o < 0 || n < 0 || o > c.length - n) throw new StringIndexOutOfBoundsException(); v = new char[n]; cnt = n; System.arraycopy(c, o, v, 0, n); }
    public String(StringBuffer b) { this(b.v, 0, b.n); }
    String(char[] c, int o, int n, boolean shared) { v = c; off = o; cnt = n; }
    public String(byte[] b) { this(b, 0, b.length); }
    public String(byte[] b, int o, int n) { if (o < 0 || n < 0 || o > b.length - n) throw new StringIndexOutOfBoundsException(); char[] c = new char[n]; for (int i = 0; i < n; i++) c[i] = (char) (b[o + i] & 255); v = c; cnt = n; }
    public String(byte[] b, String enc) throws java.io.UnsupportedEncodingException { this(b, 0, b.length, enc); }
    public String(byte[] b, int o, int n, String enc) throws java.io.UnsupportedEncodingException {
        char[] c = new char[n]; int k = 0, e = o + n; String u = enc.toUpperCase();
        if (o < 0 || n < 0 || e > b.length) throw new StringIndexOutOfBoundsException();
        if (u.equals("UTF-8") || u.equals("UTF8")) {
            if (n >= 3 && (b[o] & 255) == 0xEF && (b[o + 1] & 255) == 0xBB) o += 3;
            while (o < e) { int x = b[o++] & 255; if (x >= 0xe0 && o + 1 < e) { x = (x & 15) << 12 | (b[o] & 63) << 6 | (b[o + 1] & 63); o += 2; } else if (x >= 0xc0 && o < e) x = (x & 31) << 6 | (b[o++] & 63); c[k++] = (char) x; }
        } else if (u.startsWith("UTF-16") || u.startsWith("UNICODE") || u.startsWith("UCS-2")) {
            boolean le = u.endsWith("LE"); if (n >= 2 && !le) { int m = (b[o] & 255) << 8 | (b[o + 1] & 255); if (m == 0xfeff) o += 2; else if (m == 0xfffe) { le = true; o += 2; } }
            for (; o + 1 < e; o += 2) c[k++] = (char) (le ? (b[o + 1] & 255) << 8 | (b[o] & 255) : (b[o] & 255) << 8 | (b[o + 1] & 255));
        } else if (u.equals("WINDOWS-1251") || u.equals("CP1251")) {
            for (; o < e; o++) { int x = b[o] & 255; c[k++] = (char) (x >= 192 ? x - 192 + 0x410 : x == 168 ? 0x401 : x == 184 ? 0x451 : x); }
        } else for (; o < e; o++) c[k++] = (char) (b[o] & 255);
        v = c; cnt = k;
    }
    public int length() { return cnt; }
    public native char charAt(int i);
    public native boolean equals(Object o);
    public native int hashCode();
    public native String intern();
    private native int idx(int ch, int from);
    public String toString() { return this; }
    public boolean isEmpty() { return cnt == 0; }
    public int indexOf(int ch) { return idx(ch, 0); }
    public int indexOf(int ch, int from) { return idx(ch, from); }
    public int lastIndexOf(int ch) { return lastIndexOf(ch, cnt - 1); }
    public int lastIndexOf(int ch, int from) { for (int i = from >= cnt ? cnt - 1 : from; i >= 0; i--) if (v[off + i] == ch) return i; return -1; }
    public int indexOf(String s) { return indexOf(s, 0); }
    public int indexOf(String s, int from) { if (from < 0) from = 0; if (s.cnt == 0) return from > cnt ? cnt : from; for (int i = from; (i = idx(s.v[s.off], i)) >= 0; i++) if (startsWith(s, i)) return i; return -1; }
    public int lastIndexOf(String s) { for (int i = cnt - s.cnt; i >= 0; i--) if (startsWith(s, i)) return i; return -1; }
    public boolean contains(String s) { return indexOf(s) >= 0; }
    public boolean startsWith(String s) { return startsWith(s, 0); }
    public boolean startsWith(String s, int at) { if (at < 0 || at > cnt - s.cnt) return false; for (int i = 0; i < s.cnt; i++) if (v[off + at + i] != s.v[s.off + i]) return false; return true; }
    public boolean endsWith(String s) { return startsWith(s, cnt - s.cnt); }
    public boolean regionMatches(boolean ic, int a, String s, int b, int n) { if (a < 0 || b < 0 || a > cnt - n || b > s.cnt - n) return false; for (int i = 0; i < n; i++) { char x = v[off + a + i], y = s.v[s.off + b + i]; if (x != y && !(ic && Character.toLowerCase(x) == Character.toLowerCase(y))) return false; } return true; }
    public boolean equalsIgnoreCase(String s) { return s != null && s.cnt == cnt && regionMatches(true, 0, s, 0, cnt); }
    public int compareTo(String s) { int n = Math.min(cnt, s.cnt); for (int i = 0; i < n; i++) { int d = v[off + i] - s.v[s.off + i]; if (d != 0) return d; } return cnt - s.cnt; }
    public int compareTo(Object o) { return compareTo((String) o); }
    public String substring(int a) { return substring(a, cnt); }
    public String substring(int a, int b) { if (a < 0 || b > cnt || a > b) throw new StringIndexOutOfBoundsException(a + "," + b); return a == 0 && b == cnt ? this : new String(v, off + a, b - a, true); }
    public CharSequence subSequence(int a, int b) { return substring(a, b); }
    public String concat(String s) { return this + s; }
    public String replace(char a, char b) { if (idx(a, 0) < 0) return this; char[] c = toCharArray(); for (int i = 0; i < c.length; i++) if (c[i] == a) c[i] = b; return new String(c, 0, c.length, true); }
    public String toLowerCase() { char[] c = toCharArray(); for (int i = 0; i < c.length; i++) c[i] = Character.toLowerCase(c[i]); return new String(c, 0, c.length, true); }
    public String toUpperCase() { char[] c = toCharArray(); for (int i = 0; i < c.length; i++) c[i] = Character.toUpperCase(c[i]); return new String(c, 0, c.length, true); }
    public String trim() { int a = 0, b = cnt; while (a < b && v[off + a] <= ' ') a++; while (b > a && v[off + b - 1] <= ' ') b--; return substring(a, b); }
    public char[] toCharArray() { char[] c = new char[cnt]; System.arraycopy(v, off, c, 0, cnt); return c; }
    public void getChars(int a, int b, char[] d, int o) { if (a < 0 || b > cnt || a > b) throw new StringIndexOutOfBoundsException(); System.arraycopy(v, off + a, d, o, b - a); }
    public byte[] getBytes() { byte[] b = new byte[cnt]; for (int i = 0; i < cnt; i++) b[i] = (byte) v[off + i]; return b; }
    public byte[] getBytes(String enc) throws java.io.UnsupportedEncodingException {
        String u = enc.toUpperCase(); java.io.ByteArrayOutputStream o = new java.io.ByteArrayOutputStream();
        if (u.startsWith("UTF-16")) { for (int i = 0; i < cnt; i++) { int c = v[off + i]; if (u.endsWith("LE")) { o.write(c); o.write(c >> 8); } else { o.write(c >> 8); o.write(c); } } return o.toByteArray(); }
        if (!u.equals("UTF-8") && !u.equals("UTF8")) return getBytes();
        for (int i = 0; i < cnt; i++) { int c = v[off + i]; if (c < 128) o.write(c); else if (c < 2048) { o.write(0xc0 | c >> 6); o.write(0x80 | (c & 63)); } else { o.write(0xe0 | c >> 12); o.write(0x80 | (c >> 6 & 63)); o.write(0x80 | (c & 63)); } }
        return o.toByteArray();
    }
    public static String valueOf(Object o) { return o == null ? "null" : o.toString(); }
    public static String valueOf(char[] c) { return new String(c); }
    public static String valueOf(char[] c, int o, int n) { return new String(c, o, n); }
    public static String valueOf(boolean b) { return b ? "true" : "false"; }
    public static String valueOf(char c) { return new String(new char[]{c}, 0, 1, true); }
    public static String valueOf(int i) { return Integer.toString(i); }
    public static String valueOf(long l) { return Long.toString(l); }
    public static String valueOf(float f) { return Float.toString(f); }
    public static String valueOf(double d) { return Double.toString(d); }
}
