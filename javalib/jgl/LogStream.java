package jgl;
public class LogStream extends java.io.OutputStream {
    private final StringBuffer b = new StringBuffer();
    public synchronized void write(int c) { if (c == 10) { Native.log(b.toString()); b.setLength(0); } else if (c != 13) b.append((char) c); }
}
