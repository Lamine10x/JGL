package java.lang.ref;
public abstract class Reference { private Object o; Reference(Object o) { this.o = o; } public Object get() { return o; } public void clear() { o = null; } }
