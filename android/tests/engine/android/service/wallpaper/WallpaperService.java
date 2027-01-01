package android.service.wallpaper;
import android.content.*; import android.view.*;
public abstract class WallpaperService extends Context {
    public abstract Engine onCreateEngine();
    public class Engine { // public here, so the test can call what Android calls
        public boolean preview; private final SurfaceHolder h = new SurfaceHolder() { final Surface s = new Surface(); public Surface getSurface() { return s; } }; public SurfaceHolder getSurfaceHolder() { return h; } public boolean isPreview() { return preview; } public void setTouchEventsEnabled(boolean b) { }
        public void onCreate(SurfaceHolder h) { } public void onDestroy() { } public void onVisibilityChanged(boolean v) { } public void onSurfaceChanged(SurfaceHolder h, int f, int w, int t) { } public void onSurfaceDestroyed(SurfaceHolder h) { } public void onTouchEvent(MotionEvent e) { } public void onOffsetsChanged(float a, float b, float c, float d, int e, int f) { } public android.os.Bundle onCommand(String a, int x, int y, int z, android.os.Bundle b, boolean r) { return null; }
    }
}
