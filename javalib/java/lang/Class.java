package java.lang;
public final class Class {
    private int k;
    private Class() {}
    public static native Class forName(String n) throws ClassNotFoundException;
    public native Object newInstance() throws InstantiationException, IllegalAccessException;
    public native String getName();
    public native boolean isInstance(Object o);
    public native boolean isAssignableFrom(Class c);
    public native boolean isInterface();
    public native boolean isArray();
    public String toString() { return (isInterface() ? "interface " : "class ") + getName(); }
    public java.io.InputStream getResourceAsStream(String n) {
        if (n.startsWith("/")) n = n.substring(1);
        else { String c = getName(); int i = c.lastIndexOf('.'); if (i >= 0) n = c.substring(0, i + 1).replace('.', '/') + n; }
        while (n.startsWith("./")) n = n.substring(2);
        byte[] b = jgl.Native.resource(n);
        return b == null ? null : new java.io.ByteArrayInputStream(b);
    }
}
