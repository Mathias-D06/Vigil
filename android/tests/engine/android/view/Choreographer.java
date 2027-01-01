package android.view;
public class Choreographer {
    public interface FrameCallback { void doFrame(long t); } private static final Choreographer me = new Choreographer(); public static Choreographer getInstance() { return me; }
    public FrameCallback next; public void postFrameCallback(FrameCallback c) { next = c; } public void removeFrameCallback(FrameCallback c) { next = null; }
}
