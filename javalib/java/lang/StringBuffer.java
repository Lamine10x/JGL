package java.lang;
public final class StringBuffer implements CharSequence {
    char[] v; int n;
    public StringBuffer() { this(16); }
    public StringBuffer(int c) { v = new char[c < 4 ? 4 : c]; }
    public StringBuffer(String s) { this(s.length() + 16); append(s); }
    private void need(int k) { if (k > v.length) { char[] o = new char[Math.max(k, v.length * 2)]; System.arraycopy(v, 0, o, 0, n); v = o; } }
    public int length() { return n; }
    public int capacity() { return v.length; }
    public void ensureCapacity(int c) { need(c); }
    public void setLength(int l) { need(l); for (int i = n; i < l; i++) v[i] = 0; n = l; }
    public char charAt(int i) { if (i < 0 || i >= n) throw new StringIndexOutOfBoundsException(i); return v[i]; }
    public void setCharAt(int i, char c) { if (i < 0 || i >= n) throw new StringIndexOutOfBoundsException(i); v[i] = c; }
    public void getChars(int a, int b, char[] d, int o) { System.arraycopy(v, a, d, o, b - a); }
    public StringBuffer append(String s) { if (s == null) s = "null"; int l = s.length(); need(n + l); s.getChars(0, l, v, n); n += l; return this; }
    public StringBuffer append(Object o) { return append(String.valueOf(o)); }
    public StringBuffer append(char[] c) { return append(c, 0, c.length); }
    public StringBuffer append(char[] c, int o, int l) { need(n + l); System.arraycopy(c, o, v, n, l); n += l; return this; }
    public StringBuffer append(char c) { need(n + 1); v[n++] = c; return this; }
    public StringBuffer append(boolean b) { return append(String.valueOf(b)); }
    public StringBuffer append(int i) { return append(Integer.toString(i)); }
    public StringBuffer append(long l) { return append(Long.toString(l)); }
    public StringBuffer append(float f) { return append(Float.toString(f)); }
    public StringBuffer append(double d) { return append(Double.toString(d)); }
    public StringBuffer insert(int at, String s) { if (s == null) s = "null"; if (at < 0 || at > n) throw new StringIndexOutOfBoundsException(at); int l = s.length(); need(n + l); System.arraycopy(v, at, v, at + l, n - at); s.getChars(0, l, v, at); n += l; return this; }
    public StringBuffer insert(int at, Object o) { return insert(at, String.valueOf(o)); }
    public StringBuffer insert(int at, char[] c) { return insert(at, new String(c)); }
    public StringBuffer insert(int at, char c) { return insert(at, String.valueOf(c)); }
    public StringBuffer insert(int at, boolean c) { return insert(at, String.valueOf(c)); }
    public StringBuffer insert(int at, int c) { return insert(at, String.valueOf(c)); }
    public StringBuffer insert(int at, long c) { return insert(at, String.valueOf(c)); }
    public StringBuffer insert(int at, float c) { return insert(at, String.valueOf(c)); }
    public StringBuffer insert(int at, double c) { return insert(at, String.valueOf(c)); }
    public StringBuffer delete(int a, int b) { if (b > n) b = n; if (a < 0 || a > b) throw new StringIndexOutOfBoundsException(a); System.arraycopy(v, b, v, a, n - b); n -= b - a; return this; }
    public StringBuffer deleteCharAt(int i) { return delete(i, i + 1); }
    public StringBuffer reverse() { for (int i = 0, j = n - 1; i < j; i++, j--) { char c = v[i]; v[i] = v[j]; v[j] = c; } return this; }
    public CharSequence subSequence(int a, int b) { return new String(v, a, b - a); }
    public String toString() { return new String(v, 0, n); }
}
