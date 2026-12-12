package javax.microedition.rms;
class REnum implements RecordEnumeration {
    private RecordStore s; private RecordFilter f; private RecordComparator c; private int[] a; private int p;
    REnum(RecordStore s, RecordFilter f, RecordComparator c) { this.s = s; this.f = f; this.c = c; rebuild(); }
    public void rebuild() { int[] all = s.ids(); int n = 0; try { for (int i = 0; i < all.length; i++) { byte[] b = s.raw(all[i]); if (f != null && !f.matches(b)) continue; int id = all[i], k = n++; if (c != null) while (k > 0 && c.compare(s.raw(all[k - 1]), b) == RecordComparator.FOLLOWS) { all[k] = all[k - 1]; k--; } all[k] = id; } } catch (InvalidRecordIDException e) {} a = new int[n]; System.arraycopy(all, 0, a, 0, n); p = 0; }
    public int numRecords() { return a.length; } public boolean hasNextElement() { return p < a.length; } public boolean hasPreviousElement() { return p > 0; }
    public int nextRecordId() throws InvalidRecordIDException { if (p >= a.length) throw new InvalidRecordIDException(); return a[p++]; } public int previousRecordId() throws InvalidRecordIDException { if (p <= 0) throw new InvalidRecordIDException(); return a[--p]; }
    public byte[] nextRecord() throws InvalidRecordIDException, RecordStoreNotOpenException, RecordStoreException { return s.getRecord(nextRecordId()); } public byte[] previousRecord() throws InvalidRecordIDException, RecordStoreNotOpenException, RecordStoreException { return s.getRecord(previousRecordId()); }
    public void reset() { p = 0; } public void keepUpdated(boolean k) {} public boolean isKeptUpdated() { return false; } public void destroy() {}
}
