package javax.microedition.media;
import java.io.*;
public final class Manager {
    public static final String TONE_DEVICE_LOCATOR = "device://tone", MIDI_DEVICE_LOCATOR = "device://midi";
    public static Player createPlayer(InputStream i, String t) throws IOException, MediaException {
        if (i == null) throw new IllegalArgumentException(); byte[] b = new byte[2048]; ByteArrayOutputStream o = new ByteArrayOutputStream(); int n; while ((n = i.read(b)) > 0) o.write(b, 0, n);
        return jglPlayer(o.toByteArray(), t, t != null && t.endsWith("tone-seq"));
    }
    public static Player jglPlayer(byte[] b, String t, boolean tone) { return new SoundPlayer(b, t == null ? "audio/x-wav" : t, tone); }
    public static Player createPlayer(String l) throws IOException, MediaException {
        if (l == null) throw new IllegalArgumentException(); if (l.startsWith("device://")) return new SoundPlayer(null, "audio/x-tone-seq", true);
        int c = l.indexOf(':'); String p = l.startsWith("resource:") ? l.substring(9) : c < 0 ? l : null; if (p == null) throw new MediaException(l); while (p.startsWith("/")) p = p.substring(1);
        byte[] b = jgl.Native.resource(p); if (b == null) throw new IOException(l); return jglPlayer(b, p.endsWith(".mid") ? "audio/midi" : "audio/x-wav", false);
    }
    public static void playTone(int n, int d, int v) throws MediaException { if (n < 0 || n > 127 || d <= 0) throw new IllegalArgumentException(); jgl.Native.sndTone(n, d, Math.max(0, Math.min(100, v))); }
    public static String[] getSupportedContentTypes(String p) { return new String[]{"audio/midi", "audio/mid", "audio/x-midi", "audio/sp-midi", "audio/x-wav", "audio/wav", "audio/x-tone-seq"}; }
    public static String[] getSupportedProtocols(String c) { return new String[]{"device", "resource"}; }
    public static void tick() { SoundPlayer.tick(); }
}
