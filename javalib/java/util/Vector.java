package java.util;
public class Vector {
    protected Object[] elementData; protected int elementCount, capacityIncrement;
    public Vector() { this(10, 0); }
    public Vector(int c) { this(c, 0); }
    public Vector(int c, int inc) { elementData = new Object[c]; capacityIncrement = inc; }
    public synchronized void ensureCapacity(int k) { if (k > elementData.length) { int c = capacityIncrement > 0 ? elementData.length + capacityIncrement : elementData.length * 2; Object[] o = new Object[c < k ? k : c]; System.arraycopy(elementData, 0, o, 0, elementCount); elementData = o; } }
    private void chk(int i) { if (i < 0 || i >= elementCount) throw new ArrayIndexOutOfBoundsException(i); }
    public int size() { return elementCount; }
    public int capacity() { return elementData.length; }
    public boolean isEmpty() { return elementCount == 0; }
    public synchronized void trimToSize() { Object[] o = new Object[elementCount]; System.arraycopy(elementData, 0, o, 0, elementCount); elementData = o; }
    public synchronized void setSize(int n) { ensureCapacity(n); for (int i = n; i < elementCount; i++) elementData[i] = null; elementCount = n; }
    public synchronized Object elementAt(int i) { chk(i); return elementData[i]; }
    public synchronized Object firstElement() { if (elementCount == 0) throw new NoSuchElementException(); return elementData[0]; }
    public synchronized Object lastElement() { if (elementCount == 0) throw new NoSuchElementException(); return elementData[elementCount - 1]; }
    public synchronized void setElementAt(Object o, int i) { chk(i); elementData[i] = o; }
    public synchronized void addElement(Object o) { ensureCapacity(elementCount + 1); elementData[elementCount++] = o; }
    public synchronized void insertElementAt(Object o, int i) { if (i != elementCount) chk(i); ensureCapacity(elementCount + 1); System.arraycopy(elementData, i, elementData, i + 1, elementCount - i); elementData[i] = o; elementCount++; }
    public synchronized void removeElementAt(int i) { chk(i); System.arraycopy(elementData, i + 1, elementData, i, elementCount - i - 1); elementData[--elementCount] = null; }
    public synchronized boolean removeElement(Object o) { int i = indexOf(o); if (i < 0) return false; removeElementAt(i); return true; }
    public synchronized void removeAllElements() { for (int i = 0; i < elementCount; i++) elementData[i] = null; elementCount = 0; }
    public boolean contains(Object o) { return indexOf(o) >= 0; }
    public int indexOf(Object o) { return indexOf(o, 0); }
    public synchronized int indexOf(Object o, int i) { for (; i < elementCount; i++) if (o == null ? elementData[i] == null : o.equals(elementData[i])) return i; return -1; }
    public int lastIndexOf(Object o) { return lastIndexOf(o, elementCount - 1); }
    public synchronized int lastIndexOf(Object o, int i) { for (; i >= 0; i--) if (o == null ? elementData[i] == null : o.equals(elementData[i])) return i; return -1; }
    public synchronized void copyInto(Object[] o) { System.arraycopy(elementData, 0, o, 0, elementCount); }
    public Enumeration elements() { return new Enumeration() { int i; public boolean hasMoreElements() { return i < elementCount; } public Object nextElement() { if (i >= elementCount) throw new NoSuchElementException(); return elementData[i++]; } }; }
    public String toString() { StringBuffer b = new StringBuffer("["); for (int i = 0; i < elementCount; i++) { if (i > 0) b.append(", "); b.append(elementData[i]); } return b.append("]").toString(); }
}
