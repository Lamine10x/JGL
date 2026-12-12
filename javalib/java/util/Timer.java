package java.util;
public class Timer implements Runnable {
    private final Vector q = new Vector(); private boolean stop;
    public Timer() { new Thread(this).start(); }
    private void add(TimerTask t, long at, long p) { synchronized (q) { if (t.used || stop) throw new IllegalStateException(); t.used = true; t.next = at; t.period = p; q.addElement(t); q.notify(); } }
    public void schedule(TimerTask t, long d) { add(t, System.currentTimeMillis() + d, 0); }
    public void schedule(TimerTask t, long d, long p) { add(t, System.currentTimeMillis() + d, p); }
    public void scheduleAtFixedRate(TimerTask t, long d, long p) { add(t, System.currentTimeMillis() + d, p); }
    public void schedule(TimerTask t, Date d) { add(t, d.getTime(), 0); }
    public void schedule(TimerTask t, Date d, long p) { add(t, d.getTime(), p); }
    public void cancel() { synchronized (q) { stop = true; q.removeAllElements(); q.notify(); } }
    public void run() {
        for (;;) {
            TimerTask t = null;
            synchronized (q) {
                if (stop) return;
                for (int i = q.size() - 1; i >= 0; i--) { TimerTask x = (TimerTask) q.elementAt(i); if (x.dead) q.removeElementAt(i); else if (t == null || x.next < t.next) t = x; }
                long now = System.currentTimeMillis();
                try { if (t == null) { q.wait(); continue; } if (t.next > now) { q.wait(t.next - now); continue; } } catch (InterruptedException e) {}
                if (t.period > 0) t.next = Math.max(t.next + t.period, now); else { q.removeElement(t); }
            }
            if (!t.dead) { if (t.period <= 0) t.dead = true; try { t.run(); } catch (RuntimeException e) { e.printStackTrace(); } }
        }
    }
}
