package java.util;
public abstract class TimerTask implements Runnable { long next, period; boolean dead, used; public abstract void run(); public boolean cancel() { boolean r = !dead; dead = true; return r; } public long scheduledExecutionTime() { return next; } }
