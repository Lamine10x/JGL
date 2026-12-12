package java.io;
public class DataOutputStream extends OutputStream implements DataOutput {
    protected OutputStream out;
    public DataOutputStream(OutputStream o) { out = o; }
    public void write(int b) throws IOException { out.write(b); }
    public void write(byte[] b, int o, int n) throws IOException { out.write(b, o, n); }
    public void flush() throws IOException { out.flush(); }
    public void close() throws IOException { flush(); out.close(); }
    public void writeBoolean(boolean b) throws IOException { write(b ? 1 : 0); }
    public void writeByte(int b) throws IOException { write(b); }
    public void writeShort(int b) throws IOException { write(b >> 8); write(b); }
    public void writeChar(int b) throws IOException { writeShort(b); }
    public void writeInt(int b) throws IOException { writeShort(b >> 16); writeShort(b); }
    public void writeLong(long b) throws IOException { writeInt((int) (b >> 32)); writeInt((int) b); }
    public void writeFloat(float f) throws IOException { writeInt(Float.floatToIntBits(f)); }
    public void writeDouble(double f) throws IOException { writeLong(Double.doubleToLongBits(f)); }
    public void writeChars(String s) throws IOException { for (int i = 0; i < s.length(); i++) writeShort(s.charAt(i)); }
    public void writeUTF(String s) throws IOException { ByteArrayOutputStream o = new ByteArrayOutputStream(); for (int i = 0; i < s.length(); i++) { int c = s.charAt(i); if (c != 0 && c < 128) o.write(c); else if (c < 2048) { o.write(0xc0 | c >> 6); o.write(0x80 | (c & 63)); } else { o.write(0xe0 | c >> 12); o.write(0x80 | (c >> 6 & 63)); o.write(0x80 | (c & 63)); } } if (o.size() > 65535) throw new UTFDataFormatException(); writeShort(o.size()); write(o.toByteArray()); }
}
