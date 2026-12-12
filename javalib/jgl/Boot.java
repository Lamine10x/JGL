package jgl;
import javax.microedition.midlet.MIDlet;
import javax.microedition.lcdui.Display;
public final class Boot { // pas d'initialiseur statique ici
    static java.util.Hashtable props; static MIDlet app; static boolean started;
    private static void parse(byte[] b) {
        if (b == null) return;
        String s; try { s = new String(b, "UTF-8"); } catch (java.io.IOException e) { return; }
        String key = null; int i = 0, n = s.length();
        while (i < n) {
            int e = s.indexOf('\n', i); if (e < 0) e = n;
            String l = s.substring(i, e); i = e + 1; if (l.endsWith("\r")) l = l.substring(0, l.length() - 1);
            if (l.startsWith(" ") && key != null) { props.put(key, props.get(key) + l.substring(1)); continue; }
            int c = l.indexOf(':'); if (c <= 0) continue;
            key = l.substring(0, c).trim(); props.put(key, l.substring(c + 1).trim());
        }
    }
    public static String prop(String k) { String v = (String) props.get(k); if (v == null && k.equals("Glu-Locale")) v = System.getProperty("microedition.locale").substring(0, 2); return v; } // les jeux Glu prennent leur langue ici
    public static void main() {
        Native.bind(new Thread("main"));
        props = new java.util.Hashtable();
        try {
            parse(Native.resource("META-INF/MANIFEST.MF")); parse(Native.jad());
            String m = prop("MIDlet-1"); if (m == null) throw new RuntimeException("Pas de MIDlet-1 dans le manifeste");
            String cls = m.substring(m.lastIndexOf(',') + 1).trim();
            Native.log("MIDlet : " + cls);
            app = (MIDlet) Class.forName(cls).newInstance();
        } catch (Throwable t) { Native.log(("fr-FR".equals(System.getProperty("microedition.locale")) ? "Demarrage impossible : " : "Cannot start: ") + t); Native.quit(); return; }
        new Thread(new Runnable() { public void run() {
            try { app.jglStart(); } catch (Throwable t) { Native.log("startApp : " + t); if (Display.empty()) Native.quit(); }
        } }, "app").start();
        int[] ev = new int[3];
        for (;;) {
            try {
                while (Native.nextEvent(ev)) { if (ev[0] == 8) { stop(); return; } Display.event(ev[0], ev[1], ev[2]); }
                Display.tick();
                javax.microedition.media.Manager.tick();
                javax.microedition.rms.RecordStore.tick(false);
            } catch (Throwable t) { Native.log("evenement : " + t); }
            Native.waitEvent(15);
        }
    }
    public static void stop() {
        try { if (app != null) app.jglDestroy(); } catch (Throwable t) { Native.log("destroyApp : " + t); }
        exit();
    }
    public static void exit() { try { javax.microedition.rms.RecordStore.tick(true); } catch (Throwable t) { Native.log("rms : " + t); } Native.quit(); }
}
