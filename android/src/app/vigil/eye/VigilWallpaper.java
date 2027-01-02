package app.vigil.eye;

import android.app.WallpaperManager;
import android.content.*;
import android.hardware.*;
import android.hardware.display.DisplayManager;
import android.opengl.*;
import android.os.*;
import android.service.wallpaper.WallpaperService;
import android.util.Log;
import android.view.*;
import java.lang.reflect.Method;
import java.util.Arrays;

/** The live wallpaper itself. All drawing happens on its own thread, in step with the display. */
public final class VigilWallpaper extends WallpaperService {
    private static final Method SET_FRAME_RATE;
    static {
        Method m = null;
        if (Build.VERSION.SDK_INT >= 30) try { m = Surface.class.getMethod("setFrameRate", float.class, int.class); } catch (Exception ignored) { }
        SET_FRAME_RATE = m;
    }
    private static boolean layoutChanged(Settings a, Settings b) {
        return a.level() != b.level() || a.i("gfx") != b.i("gfx") || a.i("look") != b.i("look") ||
            a.r("chars") != b.r("chars") || a.r("density") != b.r("density") || !a.s("own_chars").equals(b.s("own_chars")) ||
            a.q("gfx_scale") != b.q("gfx_scale") || a.q("gfx_samp") != b.q("gfx_samp") ||
            a.q("gfx_cols") != b.q("gfx_cols") || a.q("gfx_shape") != b.q("gfx_shape");
    }
    @Override public Engine onCreateEngine() { return new EyeEngine(); }

    private final class EyeEngine extends Engine implements Choreographer.FrameCallback, SensorEventListener, SharedPreferences.OnSharedPreferenceChangeListener {
        private HandlerThread thread; private Handler gl;
        private EGLDisplay dpy; private EGLContext ctx; private EGLConfig cfg; private EGLSurface surf;
        private Painter painter; private Eye eye; private Settings S;
        private int w, h, asked = -1; private int badSwaps; private boolean running, dirty = true, failed; private volatile boolean visible, dead;
        private long last, next, rebuilt; private long lastTap; private float tapX, tapY;
        private final Object moveLock = new Object(); private boolean hasMove; private float moveX, moveY;
        private final Runnable moveTask = new Runnable() { public void run() {
            float x, y;
            synchronized (moveLock) { if (!hasMove) return; x = moveX; y = moveY; hasMove = false; }
            if (painter == null || !painter.ok) return;
            float[] p = painter.toEye(S, x, y); eye.look(p[0], p[1]);
        }};
        private volatile float pageOff = -1;
        private final Runnable swipeTask = new Runnable() { public void run() {
            if (!visible) return;
            float o = pageOff; if (o >= 0) eye.pageSwipe(o);
        }};
        private boolean saver, still; private int frames, ranCap; private float ran, shown; // still: paused by battery saver. ran and frames: since the limit last changed
        private final BroadcastReceiver power = new BroadcastReceiver() { @Override public void onReceive(Context c, Intent i) { readSaver(); start(); } };
        private SensorManager sensors; private Sensor tilt; private final float[] raw = new float[9], rot = new float[9], base = new float[3]; private Display screen; private int turned; private boolean based, listening;
        private int bad, count, slow, from, tried; private float good, wait = 1.5f, sum, fast, pace, hold = 120f; private int top = 4; private float disp; private final float[] gaps = new float[45];

        @Override public void onCreate(SurfaceHolder holder) {
            super.onCreate(holder); setTouchEventsEnabled(true);
            thread = new HandlerThread("vigil-gl", android.os.Process.THREAD_PRIORITY_DISPLAY); thread.start(); gl = new Handler(thread.getLooper());
            S = new Settings(Settings.tables(VigilWallpaper.this), Settings.load(VigilWallpaper.this)); eye = new Eye(S, System.nanoTime());
            getSharedPreferences(Settings.FILE, 0).registerOnSharedPreferenceChangeListener(this);
            readSaver(); registerReceiver(power, new IntentFilter(PowerManager.ACTION_POWER_SAVE_MODE_CHANGED), null, gl);
            sensors = (SensorManager) getSystemService(SENSOR_SERVICE); tilt = sensors == null ? null : sensors.getDefaultSensor(Sensor.TYPE_GAME_ROTATION_VECTOR);
            DisplayManager dm = (DisplayManager) getSystemService(DISPLAY_SERVICE); screen = dm == null ? null : dm.getDisplay(Display.DEFAULT_DISPLAY);
        }

        @Override public void onSharedPreferenceChanged(SharedPreferences p, String key) {
            if (!Settings.STAMP.equals(key)) return; // fires once per save(), even when the JSON string is identical
            final String json = Settings.load(VigilWallpaper.this);
            final int clear = p.getInt(Settings.CLEAR, 0);
            gl.post(new Runnable() { public void run() {
                Settings n = new Settings(Settings.tables(VigilWallpaper.this), json); n.autoLevel = S.autoLevel;
                if (n.i("gfx") != S.i("gfx") || n.i("fps") != S.i("fps")) { n.autoLevel = 3; top = 4; bad = count = slow = tried = 0; good = sum = disp = 0; wait = 1.5f; hold = 120f; }
                if (layoutChanged(S, n)) dirty = true;
                S = n; eye.settings(n, clear); asked = -1; listen(); shown = 0; start();
            }});
        }

        @Override public void onSurfaceChanged(SurfaceHolder holder, int format, final int width, final int height) {
            super.onSurfaceChanged(holder, format, width, height);
            if (width <= 0 || height <= 0) return;
            gl.post(new Runnable() { public void run() { w = width; h = height; dirty = true; asked = -1; open(); } });
        }

        @Override public void onSurfaceDestroyed(SurfaceHolder holder) { // wait, so nothing draws to a surface that has gone
            final ConditionVariable done = new ConditionVariable();
            if (gl.post(new Runnable() { public void run() { stop(); dropSurface(); done.open(); } })) done.block(800);
            super.onSurfaceDestroyed(holder);
        }

        @Override public void onVisibilityChanged(final boolean v) {
            gl.post(new Runnable() { public void run() {
                visible = v; listen(); if (!v) { report(); stop(); return; }
                readSaver(); eye.wake(); if ((surf == null || failed) && w > 0) open(); else start(); // another try, if the last one came at a bad moment
            }});
        }

        @Override public void onDestroy() {
            dead = true; getSharedPreferences(Settings.FILE, 0).unregisterOnSharedPreferenceChangeListener(this); unregisterReceiver(power);
            gl.post(new Runnable() { public void run() {
                stop(); visible = false; listen(); dropSurface();
                if (ctx != null) { EGL14.eglDestroyContext(dpy, ctx); ctx = null; }
                if (dpy != null) { EGL14.eglReleaseThread(); }
            }});
            thread.quitSafely(); super.onDestroy();
        }

        // ---- touch: drags move the gaze, taps change the eye
        @Override public void onTouchEvent(final MotionEvent e) {
            final int a = e.getActionMasked(); final float x = e.getX(), y = e.getY(); final long t = e.getEventTime();
            if (a == MotionEvent.ACTION_MOVE) {
                boolean post;
                synchronized (moveLock) { post = !hasMove; moveX = x; moveY = y; hasMove = true; }
                if (post) gl.post(moveTask);
                return;
            }
            if (a == MotionEvent.ACTION_CANCEL) {
                synchronized (moveLock) { hasMove = false; }
                return;
            }
            if (a == MotionEvent.ACTION_DOWN) {
                synchronized (moveLock) { hasMove = false; }
                gl.post(new Runnable() { public void run() {
                    if (painter == null || !painter.ok) return; float[] p = painter.toEye(S, x, y); eye.touchDown(p[0], p[1]);
                    if (S.i("ph_tap") != 1) return;
                    float slop = 60 * getResources().getDisplayMetrics().density;
                    if (t - lastTap < 320 && Math.hypot(x - tapX, y - tapY) < slop) { eye.tap(p[0], p[1]); lastTap = 0; } else { lastTap = t; tapX = x; tapY = y; }
                }});
            }
        }

        @Override public void onOffsetsChanged(float xOffset, float yOffset, float xStep, float yStep, int xPixels, int yPixels) {
            pageOff = xOffset;
            if (visible && gl != null && !dead) { gl.removeCallbacks(swipeTask); gl.post(swipeTask); }
        }

        @Override public Bundle onCommand(String action, final int x, final int y, int z, Bundle extras, boolean result) {
            if (WallpaperManager.COMMAND_TAP.equals(action)) gl.post(new Runnable() { public void run() {
                if (painter == null || !painter.ok || S.i("ph_tap") != 0) return; float[] p = painter.toEye(S, x, y); eye.tap(p[0], p[1]);
            }});
            return super.onCommand(action, x, y, z, extras, result);
        }

        // ---- tilt: the eye keeps looking at you, measured from however the phone is usually held
        @Override public void onSensorChanged(SensorEvent e) {
            if (!listening) return; SensorManager.getRotationMatrixFromVector(raw, e.values); int turn = screen == null ? Surface.ROTATION_0 : screen.getRotation(); if (turn != turned) { turned = turn; based = false; }
            int x = turn == Surface.ROTATION_90 ? SensorManager.AXIS_Y : turn == Surface.ROTATION_180 ? SensorManager.AXIS_MINUS_X : turn == Surface.ROTATION_270 ? SensorManager.AXIS_MINUS_Y : SensorManager.AXIS_X;
            int y = turn == Surface.ROTATION_90 ? SensorManager.AXIS_MINUS_X : turn == Surface.ROTATION_180 ? SensorManager.AXIS_MINUS_Y : turn == Surface.ROTATION_270 ? SensorManager.AXIS_X : SensorManager.AXIS_Y;
            SensorManager.remapCoordinateSystem(raw, x, y, rot);
            // rot[6..8] is "up" as the screen sees it, whichever way it is turned. The vertical tilt is the turn from the usual "up" to this one, times
            // how much of each points along the screen: with none left there is no angle to measure, and this fades to nothing where an angle would spin
            if (!based) { System.arraycopy(rot, 6, base, 0, 3); based = true; }
            float dx = rot[6] - base[0], dy = base[2] * rot[7] - base[1] * rot[8]; for (int i = 0; i < 3; i++) base[i] += (rot[6 + i] - base[i]) * .006f;
            eye.tiltX = Eye.clamp(dx, -.8f, .8f); eye.tiltY = Eye.clamp(dy, -.8f, .8f);
        }
        /** The sensor runs only while the eye is on screen, not put away for a living world, and follows the tilt. Without it the eye looks straight ahead. */
        private void listen() {
            boolean want = visible && running && !failed && tilt != null && S.f("ph_tilt") > 0 && eye.eyeOn && !still; if (want == listening) return; listening = want; based = false;
            if (want) sensors.registerListener(this, tilt, SensorManager.SENSOR_DELAY_GAME, gl); else { sensors.unregisterListener(this); eye.tiltX = eye.tiltY = 0; }
        }
        @Override public void onAccuracyChanged(Sensor s, int a) { }

        // ---- OpenGL
        private void surface(Surface s) {
            try {
                boolean fresh = dpy == null;
                if (fresh) { // dpy is only kept once everything works, so a failure here starts from nothing next time
                    EGLDisplay d = EGL14.eglGetDisplay(EGL14.EGL_DEFAULT_DISPLAY); int[] v = new int[2]; if (d == EGL14.EGL_NO_DISPLAY || !EGL14.eglInitialize(d, v, 0, v, 1)) throw broken("display");
                    EGLConfig[] c = new EGLConfig[1]; int[] n = new int[1];
                    if (!EGL14.eglChooseConfig(d, new int[]{EGL14.EGL_RED_SIZE, 8, EGL14.EGL_GREEN_SIZE, 8, EGL14.EGL_BLUE_SIZE, 8, EGL14.EGL_RENDERABLE_TYPE, EGLExt.EGL_OPENGL_ES3_BIT_KHR, EGL14.EGL_NONE}, 0, c, 0, 1, n, 0) || n[0] < 1) throw broken("config");
                    EGLContext x = EGL14.eglCreateContext(d, c[0], EGL14.EGL_NO_CONTEXT, new int[]{EGL14.EGL_CONTEXT_CLIENT_VERSION, 3, EGL14.EGL_NONE}, 0); if (x == null || x == EGL14.EGL_NO_CONTEXT) throw broken("context");
                    dpy = d; cfg = c[0]; ctx = x;
                }
                dropSurface(); EGLSurface made = EGL14.eglCreateWindowSurface(dpy, cfg, s, new int[]{EGL14.EGL_NONE}, 0); if (made == null || made == EGL14.EGL_NO_SURFACE) throw broken("surface"); surf = made;
                if (!EGL14.eglMakeCurrent(dpy, surf, surf, ctx)) {
                    int err = EGL14.eglGetError(); if (err == EGL14.EGL_CONTEXT_LOST && !fresh) { again(); return; } throw new RuntimeException("EGL current: " + err);
                }
                if (painter == null) painter = new Painter(asset("scene"), asset("cells"), asset("bloom"), asset("compose"));
                failed = false; badSwaps = 0;
            } catch (RuntimeException e) { failed = true; Log.e("Vigil", "Could not start OpenGL", e); stop(); dropSurface(); }
        }
        private String asset(String name) { return Settings.asset(VigilWallpaper.this, name + ".glsl"); }
        private void open() { Surface s = getSurfaceHolder().getSurface(); if (failed) again(); else if (s != null && s.isValid()) surface(s); else { stop(); dropSurface(); return; } start(); }
        private RuntimeException broken(String what) { return new RuntimeException("EGL " + what + ": " + EGL14.eglGetError()); }
        private void dropSurface() {
            if (surf == null) return; EGL14.eglMakeCurrent(dpy, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_CONTEXT); EGL14.eglDestroySurface(dpy, surf); surf = null;
        }

        /** Android threw the graphics context away (it can after sleep or a driver restart), so build everything again. */
        private void again() {
            Surface s = getSurfaceHolder().getSurface(); dropSurface(); if (ctx != null) EGL14.eglDestroyContext(dpy, ctx); ctx = null; dpy = null; painter = null; dirty = true;
            if (s != null && s.isValid()) surface(s); if (surf == null || failed) stop();
        }

        // ---- frames
        private void start() { if (running || !visible || surf == null || failed) return; running = true; last = next = 0; shown = ran = frames = 0; if (still) still = false; listen(); Choreographer.getInstance().postFrameCallback(this); }
        private void stop() { running = false; Choreographer.getInstance().removeFrameCallback(this); listen(); }

        private void readSaver() { PowerManager pm = (PowerManager) getSystemService(POWER_SERVICE); saver = pm != null && pm.isPowerSaveMode(); }
        /** One line for the settings page, which can't measure this itself: the wallpaper stops while it is open. */
        private void report() {
            if (isPreview() || !still && ran < 2) return; int c = S.fps.optInt(S.i("fps")), why = still ? 2 : saver && S.i("ph_saver") > 0 ? 1 : ranCap == 30 && c != 30 ? 3 : 0;
            getSharedPreferences(Settings.FILE, 0).edit().putString(Settings.RAN, "{\"fps\":" + Math.round(frames / ran) + ",\"level\":" + S.level() + ",\"auto\":" + (S.i("gfx") == 0) + ",\"why\":" + why + "}").apply();
        }
        private int limit() {
            int c = S.fps.optInt(S.i("fps"));
            boolean rest = S.on("gfx_idle") && eye.resting() && (S.f("ph_tilt") <= 0 || Math.hypot(eye.tiltX, eye.tiltY) < .06), save = S.i("ph_saver") > 0 && saver;
            return rest || save ? (c == 0 ? 30 : Math.min(c, 30)) : c;
        }

        @Override public void doFrame(long t) {
            if (!running || dead || surf == null || painter == null || failed) { stop(); return; }
            Choreographer.getInstance().postFrameCallback(this);
            int cap = limit(); if (cap != ranCap) { ranCap = cap; ran = frames = 0; } if (cap != asked) { asked = cap; hint(cap); }
            if (cap > 0) { long step = 1000000000L / cap; if (t < next - 1000000) return; next = Math.max(next + step, t - step + 1000000); if (next < t) next = t; }
            float gap = last == 0 ? .016f : (t - last) / 1e9f; last = t; shown += Math.min(gap, .1f); if (gap < .4f) { ran += gap; frames++; }
            if (S.i("gfx") == 0) adapt(gap, cap);
            try {
                if (dirty) { painter.layout(S, w, h); dirty = false; }
                float s = painter.size(S); eye.update(Math.min(.05f, gap), painter.posY(S), painter.W / 2f / s, painter.H / 2f / s); painter.draw(eye);
                if (EGL14.eglSwapBuffers(dpy, surf)) badSwaps = 0;
                else { int err = EGL14.eglGetError(); Log.w("Vigil", "swap failed " + err); if (err == EGL14.EGL_CONTEXT_LOST || ++badSwaps > 30) { badSwaps = 0; again(); } } // one bad frame can pass by itself
            } catch (RuntimeException e) {
                Log.e("Vigil", "Drawing stopped", e); // graphics memory can run out for a moment, so build everything again, but not over and over
                if (rebuilt == 0 || t - rebuilt > 60000000000L) { rebuilt = t; again(); } else { failed = true; stop(); }
            }
            if (saver && S.i("ph_saver") == 2 && shown > 2.5f && !dirty && (!eye.eyeOn || eye.open > eye.openBase * .97f)) { stop(); still = true; listen(); } // paused, but never in a blink
        }

        /** Ask for a display mode that suits the limit. Surface.setFrameRate exists from Android 11. */
        private void hint(int cap) {
            if (SET_FRAME_RATE == null) return;
            try { SET_FRAME_RATE.invoke(getSurfaceHolder().getSurface(), cap == 0 ? 120f : (float) cap, 0); } catch (Exception e) { Log.w("Vigil", "No frame rate hint", e); }
        }

        /** Auto quality: the same rules as the PC version. */
        private void adapt(float gap, int cap) {
            if (gap > .4f || cap == 30 && S.fps.optInt(S.i("fps")) != 30) { count = 0; sum = 0; return; }
            if ((wait -= gap) > 0) return; gaps[count++] = gap; sum += gap; if (count < 45) return;
            Arrays.sort(gaps); fast = gaps[9]; float mean = sum / 45; count = 0; sum = 0;
            if (disp == 0) disp = Math.min(fast, .020f); // no display is slower than 50 Hz until lowering the quality fails to help
            if (fast <= disp * 1.15f) { disp = Math.min(disp, fast); slow = 0; }
            else if (slow == 0 || Math.abs(fast - pace) > pace * .1f) { slow = 1; pace = fast; from = S.autoLevel; }
            else if (++slow > 3 && (S.autoLevel < from || S.autoLevel == 1)) { // same pace at a lower level: the display slowed down, not the drawing
                disp = fast; slow = bad = 0;
                if (S.autoLevel < from) { S.autoLevel = from; top = Math.max(top, from); wait = 1.2f; dirty = true; }
            }
            float want = Math.max(cap > 0 ? 1f / cap : 0, disp), floor = new float[]{0, 0, .020f, .011f, 0}[S.autoLevel];
            if (mean > Math.max(want * 1.22f, floor)) {
                good = 0;
                if (++bad >= 2 && S.autoLevel > 1) {
                    S.autoLevel--; if (S.autoLevel + 1 == tried) hold = Math.min(hold * 2, 3600f);
                    top = S.autoLevel; bad = 0; wait = 1.2f; dirty = true;
                }
            } else {
                bad = 0;
                if ((good += mean * 45) > 15 && S.autoLevel < top) { S.autoLevel++; if (slow > 0) from = Math.max(from, S.autoLevel); good = 0; wait = 1.2f; dirty = true; }
                else if (good > hold && top < 4) { tried = ++top; } // a busy spell should not lower the quality for ever
            }
        }
    }
}
