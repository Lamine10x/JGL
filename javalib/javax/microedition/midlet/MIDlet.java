package javax.microedition.midlet;
public abstract class MIDlet {
    protected MIDlet() {}
    protected abstract void startApp() throws MIDletStateChangeException;
    protected abstract void pauseApp();
    protected abstract void destroyApp(boolean u) throws MIDletStateChangeException;
    public final void jglStart() throws MIDletStateChangeException { startApp(); }
    public final void jglDestroy() throws MIDletStateChangeException { destroyApp(true); }
    public final void notifyDestroyed() { jgl.Boot.exit(); }
    public final void notifyPaused() {}
    public final void resumeRequest() {}
    public final String getAppProperty(String k) { return jgl.Boot.prop(k); }
    public final boolean platformRequest(String u) { return false; }
    public final int checkPermission(String p) { return 0; }
}
