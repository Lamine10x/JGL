package java.lang;
public final class System {
    private System() {}
    public static final java.io.PrintStream out = new java.io.PrintStream(new jgl.LogStream());
    public static final java.io.PrintStream err = out;
    public static native void arraycopy(Object s, int sp, Object d, int dp, int n);
    public static native long currentTimeMillis();
    public static long nanoTime() { return currentTimeMillis() * 1000000L; }
    public static native int identityHashCode(Object o);
    public static native void gc();
    private static native String locale();
    public static void exit(int c) { jgl.Native.quit(); }
    public static String getProperty(String k) {
        if (k.equals("microedition.platform")) return "Nokia6280/2.0";
        if (k.equals("microedition.configuration")) return "CLDC-1.1";
        if (k.equals("microedition.profiles")) return "MIDP-2.0";
        if (k.equals("microedition.encoding")) return "ISO-8859-1";
        if (k.equals("microedition.locale")) return locale();
        if (k.equals("microedition.media.version")) return "1.1";
        return null;
    }
}
