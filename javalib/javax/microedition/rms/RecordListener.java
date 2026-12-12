package javax.microedition.rms;
public interface RecordListener { void recordAdded(RecordStore s, int i); void recordChanged(RecordStore s, int i); void recordDeleted(RecordStore s, int i); }
