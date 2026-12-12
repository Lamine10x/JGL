package java.io;
public class PrintStream extends OutputStream {
    private final OutputStream o;
    public PrintStream(OutputStream o) { this.o = o; }
    public void write(int b) { try { o.write(b); } catch (IOException e) {} }
    public void print(String s) { if (s == null) s = "null"; for (int i = 0; i < s.length(); i++) write(s.charAt(i)); }
    public void print(Object s) { print(String.valueOf(s)); } public void print(int s) { print(String.valueOf(s)); } public void print(long s) { print(String.valueOf(s)); } public void print(char s) { write(s); } public void print(char[] s) { print(new String(s)); } public void print(boolean s) { print(String.valueOf(s)); } public void print(float s) { print(String.valueOf(s)); } public void print(double s) { print(String.valueOf(s)); }
    public void println() { write(10); }
    public void println(String s) { print(s); println(); } public void println(Object s) { print(s); println(); } public void println(int s) { print(s); println(); } public void println(long s) { print(s); println(); } public void println(char s) { print(s); println(); } public void println(char[] s) { print(s); println(); } public void println(boolean s) { print(s); println(); } public void println(float s) { print(s); println(); } public void println(double s) { print(s); println(); }
    public void flush() {} public void close() {} public boolean checkError() { return false; }
}
