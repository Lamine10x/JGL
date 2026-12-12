package java.util;
public class Calendar {
    public static final int ERA = 0, YEAR = 1, MONTH = 2, DATE = 5, DAY_OF_MONTH = 5, DAY_OF_YEAR = 6, DAY_OF_WEEK = 7, AM_PM = 9, HOUR = 10, HOUR_OF_DAY = 11, MINUTE = 12, SECOND = 13, MILLISECOND = 14;
    public static final int JANUARY = 0, FEBRUARY = 1, MARCH = 2, APRIL = 3, MAY = 4, JUNE = 5, JULY = 6, AUGUST = 7, SEPTEMBER = 8, OCTOBER = 9, NOVEMBER = 10, DECEMBER = 11;
    public static final int SUNDAY = 1, MONDAY = 2, TUESDAY = 3, WEDNESDAY = 4, THURSDAY = 5, FRIDAY = 6, SATURDAY = 7, AM = 0, PM = 1;
    private long t = System.currentTimeMillis();
    protected Calendar() {}
    public static Calendar getInstance() { return new Calendar(); }
    public static Calendar getInstance(TimeZone z) { return new Calendar(); }
    public Date getTime() { return new Date(t); }
    public void setTime(Date d) { t = d.getTime(); }
    protected long getTimeInMillis() { return t; }
    protected void setTimeInMillis(long l) { t = l; }
    public void setTimeZone(TimeZone z) {}
    public TimeZone getTimeZone() { return TimeZone.getDefault(); }
    private static long days(int y, int m, int d) { y += m / 12; m %= 12; if (m < 0) { m += 12; y--; } m++; if (m <= 2) y--; long era = (y >= 0 ? y : y - 399) / 400; long yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468; }
    private int[] f() {
        long dd = t / 86400000L, ms = t % 86400000L; if (ms < 0) { ms += 86400000L; dd--; }
        long z = dd + 719468, era = (z >= 0 ? z : z - 146096) / 146097, doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
        int d = (int) (doy - (153 * mp + 2) / 5 + 1), m = (int) (mp < 10 ? mp + 3 : mp - 9), y = (int) (yoe + era * 400) + (m <= 2 ? 1 : 0), w = (int) ((dd % 7 + 11) % 7) + 1;
        return new int[]{y, m - 1, d, (int) (ms / 3600000), (int) (ms / 60000 % 60), (int) (ms / 1000 % 60), (int) (ms % 1000), w, (int) (dd - days(y, 0, 1)) + 1};
    }
    public int get(int k) { int[] a = f(); switch (k) { case YEAR: return a[0]; case MONTH: return a[1]; case DATE: return a[2]; case HOUR_OF_DAY: return a[3]; case HOUR: return a[3] % 12; case AM_PM: return a[3] / 12; case MINUTE: return a[4]; case SECOND: return a[5]; case MILLISECOND: return a[6]; case DAY_OF_WEEK: return a[7]; case DAY_OF_YEAR: return a[8]; } return 0; }
    public void set(int k, int v) { int[] a = f(); switch (k) { case YEAR: a[0] = v; break; case MONTH: a[1] = v; break; case DATE: a[2] = v; break; case HOUR_OF_DAY: a[3] = v; break; case HOUR: a[3] = a[3] / 12 * 12 + v; break; case AM_PM: a[3] = a[3] % 12 + v * 12; break; case MINUTE: a[4] = v; break; case SECOND: a[5] = v; break; case MILLISECOND: a[6] = v; break; } t = days(a[0], a[1], a[2]) * 86400000L + a[3] * 3600000L + a[4] * 60000L + a[5] * 1000L + a[6]; }
    public boolean after(Object o) { return o instanceof Calendar && t > ((Calendar) o).t; }
    public boolean before(Object o) { return o instanceof Calendar && t < ((Calendar) o).t; }
    public boolean equals(Object o) { return o instanceof Calendar && t == ((Calendar) o).t; }
    private static String p(int i) { return i < 10 ? "0" + i : "" + i; }
    static String fmt(long l) { Calendar c = new Calendar(); c.t = l; int[] a = c.f(); return a[0] + "-" + p(a[1] + 1) + "-" + p(a[2]) + " " + p(a[3]) + ":" + p(a[4]) + ":" + p(a[5]); }
    public String toString() { return fmt(t); }
}
