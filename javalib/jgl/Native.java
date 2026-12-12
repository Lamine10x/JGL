package jgl;
public final class Native {
    public static native void present(int[] px, int w, int h);
    public static native boolean nextEvent(int[] out);
    public static native void waitEvent(int ms);
    public static native void kick();
    public static native void quit();
    public static native boolean half(); public static native int screenW();
    public static native int screenH();
    public static native byte[] resource(String n);
    public static native byte[] jad();
    public static native byte[] load(String n);
    public static native boolean store(String n, byte[] b, int len);
    public static native boolean delete(String n);
    public static native void log(String s);
    public static native int[] png(byte[] b, int o, int n, int[] info);
    public static native String input(String title, String init, int max, int flags);
    public static native void bind(Thread t);
    public static native int sndNew(byte[] d, int kind); // 0 : format inconnu
    public static native boolean sndPlay(int id, int loops);
    public static native void sndStop(int id);
    public static native int sndState(int id); // 1 joue, 0 arrete, -1 n'existe plus
    public static native void sndFree(int id);
    public static native void sndVol(int id, int v);
    public static native int sndTime(int id, boolean total); // ms
    public static native void sndSeek(int id, int ms);
    public static native void sndTone(int note, int ms, int vol);
}
