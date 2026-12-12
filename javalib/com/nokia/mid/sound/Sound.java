package com.nokia.mid.sound;
import javax.microedition.media.*;
public class Sound implements PlayerListener {
    public static final int FORMAT_TONE = 1, FORMAT_WAV = 5, SOUND_PLAYING = 0, SOUND_STOPPED = 1, SOUND_UNINITIALIZED = 3;
    private Player p; private int gain = 255, freq; private long dur; private SoundListener l;
    public Sound(byte[] b, int t) { init(b, t); } public Sound(int f, long d) { init(f, d); }
    public void init(byte[] b, int t) { release(); freq = 0; p = Manager.jglPlayer(b, t == FORMAT_WAV ? "audio/x-wav" : "audio/x-nokia-ota", false); p.addPlayerListener(this); setGain(gain); }
    public void init(int f, long d) { release(); freq = f; dur = d; }
    public void play(int loop) { try { if (freq > 0) { jgl.Native.sndTone((int) Math.floor(69.5 + 12 * Math.log(freq / 440.0) / Math.log(2)), (int) Math.min(dur, 60000) * Math.max(1, loop), gain * 100 / 255); return; } if (p == null) return; p.stop(); p.setMediaTime(0); p.setLoopCount(loop <= 0 ? -1 : loop); p.start(); if (l != null) l.soundStateChanged(this, SOUND_PLAYING); } catch (MediaException e) {} }
    public void stop() { if (p != null) try { p.stop(); } catch (MediaException e) {} }
    public void resume() { if (p != null) try { p.start(); } catch (MediaException e) {} }
    public void release() { if (p != null) { p.close(); p = null; } }
    public int getState() { return p == null ? freq > 0 ? SOUND_STOPPED : SOUND_UNINITIALIZED : p.getState() == Player.STARTED ? SOUND_PLAYING : SOUND_STOPPED; }
    public int getGain() { return gain; } public void setGain(int g) { gain = Math.max(0, Math.min(255, g)); if (p != null) ((javax.microedition.media.control.VolumeControl) p.getControl("VolumeControl")).setLevel(gain * 100 / 255); }
    public void setSoundListener(SoundListener x) { l = x; }
    public void playerUpdate(Player q, String e, Object d) { if (l != null && (e == END_OF_MEDIA || e == STOPPED)) l.soundStateChanged(this, SOUND_STOPPED); }
    public static int getConcurrentSoundCount(int t) { return 1; } public static int[] getSupportedFormats() { return new int[]{1, 5}; }
}
