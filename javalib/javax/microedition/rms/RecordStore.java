package javax.microedition.rms;
import java.io.*;
import java.util.*;
public class RecordStore {
    public static final int AUTHMODE_PRIVATE = 0, AUTHMODE_ANY = 1; private static final Hashtable all = new Hashtable(); private static Vector names;
    private final String name; private final Hashtable rec = new Hashtable(); private int next = 1, open, ver; private long mod; private boolean dirty; private final Vector ls = new Vector();
    private RecordStore(String n) { name = n; }
    private static String file(String n) { StringBuffer b = new StringBuffer("r"); for (int i = 0; i < n.length(); i++) b.append(Integer.toHexString(0x10000 | n.charAt(i)).substring(1)); return b.append(".rms").toString(); }
    private static Vector names() { if (names == null) { names = new Vector(); byte[] b = jgl.Native.load("index"); if (b != null) try { DataInputStream d = new DataInputStream(new ByteArrayInputStream(b)); int n = d.readInt(); for (int i = 0; i < n; i++) names.addElement(d.readUTF()); } catch (IOException e) {} } return names; }
    private static void saveNames() { try { ByteArrayOutputStream o = new ByteArrayOutputStream(); DataOutputStream d = new DataOutputStream(o); d.writeInt(names.size()); for (int i = 0; i < names.size(); i++) d.writeUTF((String) names.elementAt(i)); byte[] b = o.toByteArray(); jgl.Native.store("index", b, b.length); } catch (IOException e) {} }
    public static RecordStore openRecordStore(String n, boolean create) throws RecordStoreException, RecordStoreFullException, RecordStoreNotFoundException {
        if (n == null || n.length() == 0 || n.length() > 32) throw new IllegalArgumentException();
        synchronized (all) {
            RecordStore r = (RecordStore) all.get(n);
            if (r == null) {
                r = new RecordStore(n);
                if (names().contains(n)) { byte[] b = jgl.Native.load(file(n)); if (b != null) try { r.parse(b); } catch (IOException e) { jgl.Native.log("rms abime : " + n); } }
                else { if (!create) throw new RecordStoreNotFoundException(n); names.addElement(n); saveNames(); r.dirty = true; }
                all.put(n, r);
            }
            r.open++; return r;
        }
    }
    public static RecordStore openRecordStore(String n, boolean c, int a, boolean w) throws RecordStoreException { return openRecordStore(n, c); }
    public static RecordStore openRecordStore(String n, String v, String s) throws RecordStoreException { return openRecordStore(n, false); }
    public static void deleteRecordStore(String n) throws RecordStoreException { synchronized (all) { if (!names().contains(n)) throw new RecordStoreNotFoundException(n); RecordStore r = (RecordStore) all.get(n); if (r != null && r.open > 0) throw new RecordStoreException(); all.remove(n); names.removeElement(n); saveNames(); jgl.Native.delete(file(n)); } }
    public static String[] listRecordStores() { if (names().size() == 0) return null; String[] s = new String[names.size()]; names.copyInto(s); return s; }
    private void parse(byte[] b) throws IOException { DataInputStream d = new DataInputStream(new ByteArrayInputStream(b)); int nx = d.readInt(), n = d.readInt(); for (int i = 0; i < n; i++) { int id = d.readInt(); byte[] x = new byte[d.readInt()]; d.readFully(x); rec.put(new Integer(id), x); } next = nx; }
    private synchronized void save() { try { ByteArrayOutputStream o = new ByteArrayOutputStream(); DataOutputStream d = new DataOutputStream(o); d.writeInt(next); d.writeInt(rec.size()); for (Enumeration e = rec.keys(); e.hasMoreElements(); ) { Integer k = (Integer) e.nextElement(); byte[] x = (byte[]) rec.get(k); d.writeInt(k.intValue()); d.writeInt(x.length); d.write(x); } byte[] b = o.toByteArray(); if (jgl.Native.store(file(name), b, b.length)) dirty = false; else { mod = System.currentTimeMillis() + 5000; jgl.Native.log("rms : ecriture impossible"); } } catch (IOException e) {} }
    public static void tick(boolean force) { synchronized (all) { if (all.size() == 0) return; long t = System.currentTimeMillis(); for (Enumeration e = all.elements(); e.hasMoreElements(); ) { RecordStore r = (RecordStore) e.nextElement(); if (r.dirty && (force || t - r.mod > 500)) r.save(); } } }
    private void chk() throws RecordStoreNotOpenException { if (open <= 0) throw new RecordStoreNotOpenException(); }
    private Integer key(int id) throws InvalidRecordIDException { Integer k = new Integer(id); if (!rec.containsKey(k)) throw new InvalidRecordIDException("" + id); return k; }
    private void touch() { dirty = true; ver++; mod = System.currentTimeMillis(); }
    public synchronized void closeRecordStore() throws RecordStoreNotOpenException, RecordStoreException { chk(); if (--open == 0) { ls.removeAllElements(); if (dirty) save(); } }
    public synchronized int addRecord(byte[] b, int o, int n) throws RecordStoreNotOpenException, RecordStoreException, RecordStoreFullException { chk(); byte[] x = new byte[n]; if (n > 0) System.arraycopy(b, o, x, 0, n); int id = next++; rec.put(new Integer(id), x); touch(); for (int i = 0; i < ls.size(); i++) ((RecordListener) ls.elementAt(i)).recordAdded(this, id); return id; }
    public synchronized void setRecord(int id, byte[] b, int o, int n) throws RecordStoreNotOpenException, InvalidRecordIDException, RecordStoreException, RecordStoreFullException { chk(); Integer k = key(id); byte[] x = new byte[n]; if (n > 0) System.arraycopy(b, o, x, 0, n); rec.put(k, x); touch(); for (int i = 0; i < ls.size(); i++) ((RecordListener) ls.elementAt(i)).recordChanged(this, id); }
    public synchronized void deleteRecord(int id) throws RecordStoreNotOpenException, InvalidRecordIDException, RecordStoreException { chk(); rec.remove(key(id)); touch(); for (int i = 0; i < ls.size(); i++) ((RecordListener) ls.elementAt(i)).recordDeleted(this, id); }
    byte[] raw(int id) throws InvalidRecordIDException { return (byte[]) rec.get(key(id)); }
    public synchronized byte[] getRecord(int id) throws RecordStoreNotOpenException, InvalidRecordIDException, RecordStoreException { chk(); byte[] b = raw(id); if (b.length == 0) return null; byte[] c = new byte[b.length]; System.arraycopy(b, 0, c, 0, b.length); return c; }
    public synchronized int getRecord(int id, byte[] d, int o) throws RecordStoreNotOpenException, InvalidRecordIDException, RecordStoreException { chk(); byte[] b = raw(id); System.arraycopy(b, 0, d, o, b.length); return b.length; }
    public int getRecordSize(int id) throws RecordStoreNotOpenException, InvalidRecordIDException, RecordStoreException { chk(); return raw(id).length; }
    public int getNumRecords() throws RecordStoreNotOpenException { chk(); return rec.size(); } public int getNextRecordID() throws RecordStoreNotOpenException, RecordStoreException { chk(); return next; } public String getName() throws RecordStoreNotOpenException { return name; } public int getVersion() throws RecordStoreNotOpenException { return ver; } public long getLastModified() throws RecordStoreNotOpenException { return mod; }
    public int getSize() throws RecordStoreNotOpenException { int n = 0; for (Enumeration e = rec.elements(); e.hasMoreElements(); ) n += ((byte[]) e.nextElement()).length; return n; } public int getSizeAvailable() throws RecordStoreNotOpenException { return 1 << 20; } public void setMode(int a, boolean w) throws RecordStoreException {}
    public void addRecordListener(RecordListener l) { if (!ls.contains(l)) ls.addElement(l); } public void removeRecordListener(RecordListener l) { ls.removeElement(l); }
    synchronized int[] ids() { int[] a = new int[rec.size()]; int n = 0; for (Enumeration e = rec.keys(); e.hasMoreElements(); ) { int k = ((Integer) e.nextElement()).intValue(), i = n++; while (i > 0 && a[i - 1] > k) { a[i] = a[i - 1]; i--; } a[i] = k; } return a; }
    public RecordEnumeration enumerateRecords(RecordFilter f, RecordComparator c, boolean keep) throws RecordStoreNotOpenException { chk(); return new REnum(this, f, c); }
}
