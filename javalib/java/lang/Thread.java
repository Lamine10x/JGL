package java.lang;
public class Thread implements Runnable {
    private int vm; // premier champ : connu de la VM
    private Runnable r; private String name; private int prio = 5; private boolean intr;
    public static final int MIN_PRIORITY = 1, NORM_PRIORITY = 5, MAX_PRIORITY = 10;
    private static int seq; private static Thread mainT;
    public Thread() { this(null, "Thread-" + seq++); }
    public Thread(String n) { this(null, n); }
    public Thread(Runnable r) { this(r, "Thread-" + seq++); }
    public Thread(Runnable r, String n) { this.r = r; name = n; }
    public void run() { if (r != null) r.run(); }
    public native void start();
    public static native Thread currentThread();
    public static native void sleep(long ms) throws InterruptedException;
    public static native void yield();
    public final native boolean isAlive();
    public final void join() throws InterruptedException { while (isAlive()) sleep(5); }
    public void interrupt() { intr = true; }
    public boolean isInterrupted() { return intr; }
    public final void setPriority(int p) { prio = p; }
    public final int getPriority() { return prio; }
    public final String getName() { return name; }
    public static int activeCount() { return 1; }
    public String toString() { return "Thread[" + name + "]"; }
}
