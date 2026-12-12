package demo;
import java.io.*;
import java.util.*;
import javax.microedition.lcdui.*;
import javax.microedition.lcdui.game.*;
import javax.microedition.midlet.MIDlet;
import javax.microedition.rms.RecordStore;

// Mini-jeu + auto-tests de la VM (resultats dans jgl/log.txt)
public class Demo extends MIDlet implements CommandListener {
    static int ok, ko; List menu; Game game;
    static void t(String n, boolean b) { if (b) ok++; else { ko++; System.out.println("ECHEC " + n); } }
    interface Op { int f(int x); }
    static class A implements Op { public int f(int x) { return x + 1; } static int init = 7; static { init *= 6; } }
    static class B extends A { public int f(int x) { return super.f(x) * 2; } }
    static class Bad { static int v; static { v = 3; } synchronized void boum() { throw new IllegalStateException("boum"); } }
    static int fin() { int i = 1; try { i = 2; throw new RuntimeException("x"); } catch (RuntimeException e) { i = 3; return i; } finally { i = 9; } }
    static int sw(String s, int k) { switch (k) { case 1: return 10; case 2: return 20; case 1000: return 30; case -5: return 40; } return s.length(); }
    static int rec(int n) { return n == 0 ? 0 : rec(n + 1); }
    static void selftest() {
        t("int", 7 / -2 == -3 && 7 % -2 == 1 && -7 >> 1 == -4 && -7 >>> 28 == 15 && (Integer.MIN_VALUE / -1) == Integer.MIN_VALUE);
        long l = 0x123456789ABCDEFL; t("long", l * 3 == 0x369D0369D0369CDL && (l >>> 36) == 0x123456 && (int) (l >> 8) == 0x6789ABCD && Long.toString(Long.MIN_VALUE).equals("-9223372036854775808"));
        t("parse", Integer.parseInt("-123") == -123 && Integer.toHexString(-1).equals("ffffffff") && Long.parseLong("9999999999") == 9999999999L);
        float f = 1.5f; double d = 2.25; t("float", f * 2 == 3f && (int) -2.7f == -2 && (int) Float.NaN == 0 && d * d == 5.0625 && (long) 1e30 == Long.MAX_VALUE && ("" + 1.1f).equals("1.1") && ("" + 100.0).equals("100.0"));
        t("math", Math.abs(Math.sin(Math.PI / 6) - 0.5) < 1e-9 && Math.floor(-1.5) == -2.0 && Math.sqrt(144) == 12.0);
        Op o = new B(); t("iface", o.f(4) == 10 && o instanceof A && !(((Object) "x") instanceof Op)); t("clinit", A.init == 42 && Bad.v == 3);
        t("finally", fin() == 3); t("switch", sw("abc", 1) + sw("", 1000) + sw("", -5) + sw("abc", 99) == 83);
        try { Object x = "s"; Integer i = (Integer) x; t("cast", false); } catch (ClassCastException e) { t("cast", true); }
        try { int[] a = new int[2]; a[2] = 1; t("aioobe", false); } catch (ArrayIndexOutOfBoundsException e) { t("aioobe", true); }
        try { Object[] a = new String[1]; a[0] = new Integer(1); t("ase", false); } catch (ArrayStoreException e) { t("ase", true); }
        try { String s = null; s.length(); t("npe", false); } catch (NullPointerException e) { t("npe", true); }
        try { int z = 0; z = 1 / z; t("div", false); } catch (ArithmeticException e) { t("div", true); }
        try { rec(1); t("so", false); } catch (StackOverflowError e) { t("so", true); }
        Bad bad = new Bad(); try { bad.boum(); } catch (IllegalStateException e) { t("msg", e.getMessage().equals("boum")); } synchronized (bad) { t("unlock", true); }
        int[][][] m = new int[3][4][]; t("multi", m.length == 3 && m[2].length == 4 && m[1][1] == null); long[] la = new long[5]; la[3] = l; double[] da = {1, 2.5}; t("arrays", la[3] == l && da[1] == 2.5);
        Hashtable h = new Hashtable(); for (int i = 0; i < 500; i++) h.put("k" + i, new Integer(i)); int s = 0; for (Enumeration e = h.elements(); e.hasMoreElements(); ) s += ((Integer) e.nextElement()).intValue(); t("hash", s == 124750 && ((Integer) h.get("k77")).intValue() == 77 && h.remove("k77") != null && h.get("k77") == null);
        Vector v = new Vector(); v.addElement("a"); v.insertElementAt("b", 0); t("vector", v.toString().equals("[b, a]")); StringBuffer sb = new StringBuffer("abc"); sb.insert(1, 42).reverse().append('!'); t("sb", sb.toString().equals("cb24a!"));
        t("string", "bonjour".substring(3).equals("jour") && " x ".trim().equals("x") && "aXb".toLowerCase().indexOf("xb") == 1 && "\u00e9t\u00e9".length() == 3 && "a" + "b" == "ab");
        t("random", new Random(42).nextInt() == -1170105035); Calendar c = Calendar.getInstance(); c.setTime(new Date(951782400000L)); t("cal", c.get(Calendar.YEAR) == 2000 && c.get(Calendar.MONTH) == 1 && c.get(Calendar.DAY_OF_MONTH) == 29 && c.get(Calendar.DAY_OF_WEEK) == 3);
        try { ByteArrayOutputStream bo = new ByteArrayOutputStream(); DataOutputStream dos = new DataOutputStream(bo); dos.writeUTF("h\u00e9"); dos.writeLong(l); dos.writeFloat(1.25f); DataInputStream di = new DataInputStream(new ByteArrayInputStream(bo.toByteArray())); t("io", di.readUTF().equals("h\u00e9") && di.readLong() == l && di.readFloat() == 1.25f); } catch (IOException e) { t("io", false); }
        try { t("forName", Class.forName("demo.Demo$B").newInstance() instanceof A); } catch (Exception e) { t("forName " + e, false); } try { Class.forName("pas.La"); t("cnf", false); } catch (ClassNotFoundException e) { t("cnf", true); }
        Object[] keep = new Object[200]; for (int i = 0; i < 60000; i++) keep[i % 200] = new byte[i % 3000]; boolean gc = true; for (int i = 0; i < 200; i++) gc &= ((byte[]) keep[i]).length == (59800 + i) % 3000; t("gc", gc);
        Object k = null; for (int i = 0; i < 200000; i++) k = new Object[]{k}; int dep = 0; System.gc(); for (int i = 0; i < 30; i++) keep[i] = new byte[1 << 19]; for (Object x = k; x != null; x = ((Object[]) x)[0]) dep++; t("gcDeep " + dep, dep == 200000);
        final int[] cnt = {0}; final Object lk = new Object(); Thread[] th = new Thread[4]; for (int i = 0; i < 4; i++) { th[i] = new Thread() { public void run() { for (int j = 0; j < 5000; j++) synchronized (lk) { int x = cnt[0]; if (j % 700 == 0) Thread.yield(); cnt[0] = x + 1; } } }; th[i].start(); } try { for (int i = 0; i < 4; i++) th[i].join(); } catch (InterruptedException e) {} t("threads " + cnt[0], cnt[0] == 20000);
        final boolean[] fl = {false}; new Thread() { public void run() { synchronized (lk) { fl[0] = true; lk.notifyAll(); } } }.start(); synchronized (lk) { try { while (!fl[0]) lk.wait(2000); long t0 = System.currentTimeMillis(); lk.wait(50); t("wait", fl[0] && System.currentTimeMillis() - t0 >= 45); } catch (InterruptedException e) {} }
        try { RecordStore r = RecordStore.openRecordStore("test", true); int n0 = r.getNumRecords(); byte[] b = {1, 2, 3}; int id = r.addRecord(b, 0, 3); r.closeRecordStore(); r = RecordStore.openRecordStore("test", false); t("rms", r.getNumRecords() == n0 + 1 && r.getRecord(id)[2] == 3); if (n0 > 0) t("rms persistant", r.getRecord(1)[1] == 2); System.out.println("rms : " + n0 + " anciens"); r.closeRecordStore(); } catch (Exception e) { t("rms " + e, false); }
        Image im = Image.createImage(8, 8); Graphics g = im.getGraphics(); g.setColor(0xff0000); g.fillRect(2, 1, 3, 1); int[] px = new int[64]; im.getRGB(px, 0, 8, 0, 0, 8, 8); t("gfx", px[10] == 0xffff0000 && px[9] == -1); Image r90 = Image.createImage(im, 0, 0, 8, 8, Sprite.TRANS_ROT90); r90.getRGB(px, 0, 8, 0, 0, 8, 8); t("rot90", px[2 * 8 + 6] == 0xffff0000);
        long t0 = System.currentTimeMillis(); int z = 0; for (int i = 0; i < 2000000; i++) z += i ^ z; long dt = System.currentTimeMillis() - t0;
        System.out.println("AUTOTEST : " + ok + " reussis, " + ko + " echecs ; boucle 2M = " + dt + " ms (" + z + ")");
    }
    static byte[] tune() { // petit MIDI fabrique en memoire
        int[] n = {60, 64, 67, 72, 67, 64, 62, 65, 69, 74, 69, 65, 60, 64, 67, 72}; ByteArrayOutputStream o = new ByteArrayOutputStream(); int[] h = {'M','T','h','d',0,0,0,6,0,0,0,1,0,96,'M','T','r','k',0,0,0,n.length * 16 + 10,0,0xff,0x51,3,6,0xdd,0xd0,0,0xc0,0};
        h[21] = n.length * 16 % 256 + 14; h[20] = (n.length * 16 + 14) / 256; h[21] = (n.length * 16 + 14) % 256; for (int i = 0; i < h.length; i++) o.write(h[i]);
        for (int i = 0; i < n.length; i++) { int[] e = {0, 0x90, n[i], 100, 0, 0x99, i % 2 == 0 ? 36 : 42, 90, 24, 0x80, n[i], 0, 0, 0x89, 36, 0}; for (int j = 0; j < 16; j++) o.write(e[j]); }
        o.write(0); o.write(0xff); o.write(0x2f); o.write(0); return o.toByteArray();
    }
    static javax.microedition.media.Player music(int loops) throws Exception { javax.microedition.media.Player p = javax.microedition.media.Manager.createPlayer(new ByteArrayInputStream(tune()), "audio/midi"); p.setLoopCount(loops); p.start(); return p; }
    static void mediatest() {
        try { Image j = Image.createImage("/photo.jpg"); int[] q = new int[1]; j.getRGB(q, 0, 1, 10, 10, 1, 1); int r = q[0] >> 16 & 255, b = q[0] & 255; t("jpeg " + Integer.toHexString(q[0]), j.getWidth() == 64 && j.getHeight() == 48 && r > 200 && b < 60); j = Image.createImage("/photop.jpg"); t("jpeg progressif", j.getWidth() == 64); } catch (Throwable e) { t("jpeg " + e, false); }
        try {
            final String[] got = {""}; javax.microedition.media.Player p = music(1); p.addPlayerListener(new javax.microedition.media.PlayerListener() { public void playerUpdate(javax.microedition.media.Player q, String e, Object d) { got[0] += e; } });
            long d = p.getDuration() / 1000; t("midi duree " + d, d > 1750 && d < 1950); Thread.sleep(500); t("midi joue", p.getState() == 400 && p.getMediaTime() > 300000); Thread.sleep(2000); t("midi fin " + got[0], p.getState() == 300 && got[0].equals("endOfMedia")); p.close();
            javax.microedition.media.Player k = javax.microedition.media.Manager.createPlayer("device://tone"); k.realize(); ((javax.microedition.media.control.ToneControl) k.getControl("ToneControl")).setSequence(new byte[]{-2, 1, -3, 30, -4, 64, -5, 0, 69, 16, -6, 0, -7, 0, 81, 16, -7, 0}); d = k.getDuration() / 1000; t("tonalites " + d, d > 1450 && d < 1550); k.start(); Thread.sleep(1600); k.close();
            byte[] w = new byte[44 + 8000]; String hs = "RIFF....WAVEfmt "; for (int i = 0; i < 16; i++) w[i] = (byte) hs.charAt(i); w[16] = 16; w[20] = 1; w[22] = 1; w[24] = 0x40; w[25] = 0x1f; w[28] = 0x40; w[29] = 0x1f; w[32] = 1; w[34] = 8; w[36] = 'd'; w[37] = 'a'; w[38] = 't'; w[39] = 'a'; w[40] = 0x40; w[41] = 0x1f; for (int i = 0; i < 8000; i++) w[44 + i] = (byte) (128 + 80 * Math.sin(i * Math.PI * 2 * 1000 / 8000));
            p = javax.microedition.media.Manager.createPlayer(new ByteArrayInputStream(w), "audio/x-wav"); d = p.getDuration() / 1000; t("wav " + d, d == 1000); p.start(); Thread.sleep(1100); p.close();
            javax.microedition.media.Manager.playTone(72, 300, 80); Thread.sleep(400);
            byte[] ota = {2, 0x4a, 0x3a, 0x40, 0x04, 0, 0, 0}; com.nokia.mid.sound.Sound ns = new com.nokia.mid.sound.Sound(ota, 1); ns.play(1); ns.stop();
        } catch (Throwable e) { t("son " + e, false); }
        System.out.println("MEDIATEST : " + ok + " reussis, " + ko + " echecs");
    }
    protected void startApp() {
        if (menu == null) {
            selftest(); mediatest();
            menu = new List("JGL Demo", List.IMPLICIT, new String[]{"Jouer", "Formulaire", "Musique", "Tests : " + ok + " ok, " + ko + " ko", "Quitter"}, null);
            menu.addCommand(new Command("Quitter", Command.EXIT, 1)); menu.setCommandListener(this);
        }
        Display.getDisplay(this).setCurrent(menu);
    }
    protected void pauseApp() {}
    protected void destroyApp(boolean u) {}
    public void commandAction(Command c, Displayable d) {
        if (d != menu) { if (game != null) game.stop = true; Display.getDisplay(this).setCurrent(menu); return; }
        int i = menu.getSelectedIndex();
        if (c.getCommandType() == Command.EXIT || i == 4) { notifyDestroyed(); return; }
        if (i == 0) { game = new Game(this); Display.getDisplay(this).setCurrent(game); new Thread(game).start(); }
        else if (i == 2) try { music(2); } catch (Exception e) {}
        else if (i == 1) { Form f = new Form("Formulaire"); f.append("Texte assez long pour passer \u00e0 la ligne tout seul."); f.append(new TextField("Nom", "Mario", 20, 0)); ChoiceGroup cg = new ChoiceGroup("Niveau", Choice.EXCLUSIVE, new String[]{"Facile", "Difficile"}, null); f.append(cg); f.append(new Gauge("Volume", true, 10, 4)); f.addCommand(new Command("Retour", Command.BACK, 1)); f.setCommandListener(this); Display.getDisplay(this).setCurrent(f); }
    }
    static class Game extends GameCanvas implements Runnable {
        volatile boolean stop; final Demo demo; int px, score, best, frames, fps; final Random rnd = new Random(); final int[] sx = new int[6], sy = new int[6], sv = new int[6];
        Game(Demo d) { super(false); demo = d; setFullScreenMode(true); }
        protected void keyPressed(int k) { if (k == -7) { stop = true; Display.getDisplay(demo).setCurrent(demo.menu); } }
        void spawn(int i, int W) { sx[i] = rnd.nextInt(W - 16); sy[i] = -20 - rnd.nextInt(200); sv[i] = 2 + rnd.nextInt(3); }
        public void run() {
            int W = getWidth(), H = getHeight(); Graphics g = getGraphics(); px = W / 2; for (int i = 0; i < 6; i++) spawn(i, W);
            Image ship = Image.createImage(16, 16); Graphics q = ship.getGraphics(); q.setColor(0x101830); q.fillRect(0, 0, 16, 16); q.setColor(0xffc020); q.fillTriangle(8, 0, 0, 15, 15, 15);
            long last = System.currentTimeMillis();
            while (!stop) {
                long t = System.currentTimeMillis(); int k = getKeyStates(); if ((k & LEFT_PRESSED) != 0 && px > 8) px -= 4; if ((k & RIGHT_PRESSED) != 0 && px < W - 8) px += 4;
                g.setColor(0x101830); g.fillRect(0, 0, W, H); g.drawImage(ship, px, H - 20, Graphics.HCENTER | Graphics.TOP);
                for (int i = 0; i < 6; i++) { sy[i] += sv[i]; if (sy[i] > H) { spawn(i, W); score++; } g.setColor(0x40a0ff); g.fillArc(sx[i], sy[i], 16, 16, 0, 360); g.setColor(0xffffff); g.drawArc(sx[i], sy[i], 15, 15, 45, 180); if (sy[i] > H - 34 && sy[i] < H - 6 && Math.abs(sx[i] + 8 - px) < 14) { best = Math.max(best, score); score = 0; spawn(i, W); } }
                g.setColor(0xffffff); g.drawString("Score " + score + "  Record " + best, 3, 2, 0); g.drawString(fps + " ips", W - 3, 2, Graphics.TOP | Graphics.RIGHT); flushGraphics();
                frames++; long n = System.currentTimeMillis(); if (n - last >= 1000) { fps = frames; frames = 0; last = n; } try { Thread.sleep(Math.max(1, 33 - (n - t))); } catch (InterruptedException e) {}
            }
        }
    }
}
