package java.util;
public class Hashtable {
    static class E { Object k, v; int h; E n; }
    private E[] t; private int n;
    public Hashtable() { this(11); }
    public Hashtable(int c) { t = new E[c < 4 ? 4 : c]; }
    public int size() { return n; }
    public boolean isEmpty() { return n == 0; }
    private E find(Object k) { int h = k.hashCode(); for (E e = t[(h & 0x7fffffff) % t.length]; e != null; e = e.n) if (e.h == h && k.equals(e.k)) return e; return null; }
    public synchronized Object get(Object k) { E e = find(k); return e == null ? null : e.v; }
    public synchronized boolean containsKey(Object k) { return find(k) != null; }
    public synchronized boolean contains(Object v) { if (v == null) throw new NullPointerException(); for (int i = 0; i < t.length; i++) for (E e = t[i]; e != null; e = e.n) if (v.equals(e.v)) return true; return false; }
    public synchronized Object put(Object k, Object v) {
        if (v == null) throw new NullPointerException();
        E e = find(k); if (e != null) { Object o = e.v; e.v = v; return o; }
        if (n >= t.length) rehash();
        e = new E(); e.k = k; e.v = v; e.h = k.hashCode(); int i = (e.h & 0x7fffffff) % t.length; e.n = t[i]; t[i] = e; n++; return null;
    }
    protected void rehash() { E[] o = t; t = new E[o.length * 2 + 1]; for (int i = 0; i < o.length; i++) for (E e = o[i]; e != null; ) { E x = e.n; int j = (e.h & 0x7fffffff) % t.length; e.n = t[j]; t[j] = e; e = x; } }
    public synchronized Object remove(Object k) { int h = k.hashCode(), i = (h & 0x7fffffff) % t.length; E p = null; for (E e = t[i]; e != null; p = e, e = e.n) if (e.h == h && k.equals(e.k)) { if (p == null) t[i] = e.n; else p.n = e.n; n--; return e.v; } return null; }
    public synchronized void clear() { for (int i = 0; i < t.length; i++) t[i] = null; n = 0; }
    private class En implements Enumeration { int i; E e; boolean key; En(boolean k) { key = k; adv(); } void adv() { while (e == null && i < t.length) e = t[i++]; } public boolean hasMoreElements() { return e != null; } public Object nextElement() { if (e == null) throw new NoSuchElementException(); Object o = key ? e.k : e.v; e = e.n; adv(); return o; } }
    public Enumeration keys() { return new En(true); }
    public Enumeration elements() { return new En(false); }
    public String toString() { StringBuffer b = new StringBuffer("{"); for (Enumeration e = keys(); e.hasMoreElements(); ) { Object k = e.nextElement(); if (b.length() > 1) b.append(", "); b.append(k).append('=').append(get(k)); } return b.append("}").toString(); }
}
