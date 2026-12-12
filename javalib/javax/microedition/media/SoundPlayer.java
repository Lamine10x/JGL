package javax.microedition.media;
import jgl.Native;
// Lecteur MMAPI : le son est decode et joue par source/audio.c. Format inconnu : lecteur muet de 2 s.
public class SoundPlayer implements Player, javax.microedition.media.control.VolumeControl, javax.microedition.media.control.ToneControl {
    private int st = UNREALIZED, loop = 1, vol = 100, id, seek; private boolean mute, bad, tone; private byte[] data; private long t0; private final String type; private final java.util.Vector ls = new java.util.Vector(); private static final java.util.Vector on = new java.util.Vector();
    SoundPlayer(byte[] d, String t, boolean tn) { data = d; type = t; tone = tn; }
    private void ev(String e) { Object[] l; synchronized (ls) { l = new Object[ls.size()]; ls.copyInto(l); } for (int i = 0; i < l.length; i++) ((PlayerListener) l[i]).playerUpdate(this, e, new Long(getMediaTime())); }
    private void chk() { if (st == CLOSED) throw new IllegalStateException(); }
    private boolean load() { if (bad || data == null) return false; if (id != 0 && Native.sndState(id) >= 0) return true; id = Native.sndNew(data, tone ? 1 : 0); bad = id == 0; if (bad) Native.log("son non gere : " + type); else level(); return !bad; }
    private void level() { if (id != 0) Native.sndVol(id, mute ? 0 : vol); }
    public synchronized void realize() { chk(); if (st < REALIZED) st = REALIZED; }
    public synchronized void prefetch() { chk(); if (st < PREFETCHED) { load(); st = PREFETCHED; } }
    public void start() { synchronized (this) { chk(); if (st == STARTED) return; boolean fresh = id == 0 || Native.sndState(id) < 0; if (load()) { if (fresh && seek > 0) Native.sndSeek(id, seek); Native.sndPlay(id, loop); } seek = 0; st = STARTED; t0 = System.currentTimeMillis(); on.addElement(this); } ev(PlayerListener.STARTED); }
    public void stop() { synchronized (this) { chk(); if (st != STARTED) return; if (id != 0) { seek = Math.max(0, Native.sndTime(id, false)); Native.sndStop(id); } st = PREFETCHED; on.removeElement(this); } ev(PlayerListener.STOPPED); }
    public void deallocate() { chk(); if (st == STARTED) stop(); if (st > REALIZED) { Native.sndFree(id); id = 0; st = REALIZED; } }
    public void close() { synchronized (this) { if (st == CLOSED) return; on.removeElement(this); Native.sndFree(id); id = 0; data = null; st = CLOSED; } ev(PlayerListener.CLOSED); }
    private void check(long now) {
        synchronized (this) { if (st != STARTED) return; int s = id == 0 ? -1 : Native.sndState(id); if (s == 1 || (s < 0 && (loop < 0 || now - t0 < 2000))) return; on.removeElement(this); st = PREFETCHED; seek = 0; }
        ev(PlayerListener.END_OF_MEDIA);
    }
    static void tick() { if (on.size() == 0) return; long t = System.currentTimeMillis(); for (int i = on.size() - 1; i >= 0; i--) { SoundPlayer p = null; synchronized (on) { if (i < on.size()) p = (SoundPlayer) on.elementAt(i); } if (p != null) p.check(t); } }
    public long setMediaTime(long t) { chk(); int ms = (int) (t / 1000); if (load()) Native.sndSeek(id, ms); else seek = ms; return t; }
    public long getMediaTime() { if (st == CLOSED) return TIME_UNKNOWN; int t = id == 0 ? -1 : Native.sndTime(id, false); return t >= 0 ? t * 1000L : st == STARTED ? (System.currentTimeMillis() - t0) * 1000 : 0; }
    public int getState() { return st; }
    public long getDuration() { if (st == CLOSED || !load()) return TIME_UNKNOWN; return Native.sndTime(id, true) * 1000L; }
    public String getContentType() { return type; }
    public void setLoopCount(int n) { if (n == 0) throw new IllegalArgumentException(); chk(); loop = n; }
    public void addPlayerListener(PlayerListener l) { if (l != null && !ls.contains(l)) ls.addElement(l); }
    public void removePlayerListener(PlayerListener l) { ls.removeElement(l); }
    public Control getControl(String s) { return s.endsWith("VolumeControl") || (tone && s.endsWith("ToneControl")) ? this : null; }
    public Control[] getControls() { return new Control[]{this}; }
    public void setMute(boolean b) { mute = b; level(); } public boolean isMuted() { return mute; }
    public int setLevel(int l) { vol = Math.max(0, Math.min(100, l)); level(); return vol; } public int getLevel() { return vol; }
    public void setSequence(byte[] b) { if (b == null) throw new IllegalArgumentException(); Native.sndFree(id); id = 0; bad = false; data = b; }
}
