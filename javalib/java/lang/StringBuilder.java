package java.lang;
public final class StringBuilder implements CharSequence {
    private final StringBuffer b;
    public StringBuilder() { b = new StringBuffer(); }
    public StringBuilder(int n) { b = new StringBuffer(n); }
    public StringBuilder(String s) { b = new StringBuffer(s); }
    public StringBuilder append(String s) { b.append(s); return this; }
    public StringBuilder append(Object s) { b.append(s); return this; }
    public StringBuilder append(char s) { b.append(s); return this; }
    public StringBuilder append(char[] s) { b.append(s); return this; }
    public StringBuilder append(int s) { b.append(s); return this; }
    public StringBuilder append(long s) { b.append(s); return this; }
    public StringBuilder append(boolean s) { b.append(s); return this; }
    public StringBuilder append(float s) { b.append(s); return this; }
    public StringBuilder append(double s) { b.append(s); return this; }
    public StringBuilder insert(int i, String s) { b.insert(i, s); return this; }
    public StringBuilder deleteCharAt(int i) { b.deleteCharAt(i); return this; }
    public StringBuilder reverse() { b.reverse(); return this; }
    public void setLength(int n) { b.setLength(n); }
    public int length() { return b.length(); }
    public char charAt(int i) { return b.charAt(i); }
    public CharSequence subSequence(int x, int y) { return b.subSequence(x, y); }
    public String toString() { return b.toString(); }
}
