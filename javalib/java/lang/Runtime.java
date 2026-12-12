package java.lang;
public class Runtime {
    private static final Runtime r = new Runtime();
    public static Runtime getRuntime() { return r; }
    private static native long free();
    private static native long total();
    public long freeMemory() { return free(); }
    public long totalMemory() { return total(); }
    public void gc() { System.gc(); }
    public void exit(int c) { System.exit(c); }
}
