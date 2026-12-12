package java.lang;
public class Throwable {
    private String msg; // premier champ : connu de la VM
    public Throwable() {}
    public Throwable(String m) { msg = m; }
    public String getMessage() { return msg; }
    public String getLocalizedMessage() { return getMessage(); }
    public String toString() { String m = getMessage(), n = getClass().getName(); return m == null ? n : n + ": " + m; }
    public void printStackTrace() { System.err.println("[trace] " + this); }
    public Throwable fillInStackTrace() { return this; }
}
