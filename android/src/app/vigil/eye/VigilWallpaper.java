package app.vigil.eye;

import android.app.WallpaperManager;
import android.content.*;
import android.hardware.*;
import android.opengl.*;
import android.os.*;
import android.service.wallpaper.WallpaperService;
import android.util.Log;
import android.view.*;
import java.util.Arrays;

/** The live wallpaper itself. All drawing happens on its own thread, in step with the display. */
public final class VigilWallpaper extends WallpaperService {
    @Override public Engine onCreateEngine() { return new EyeEngine(); }

    private final class EyeEngine extends Engine implements Choreographer.FrameCallback, SensorEventListener, SharedPreferences.OnSharedPreferenceChangeListener {
        private HandlerThread thread; private Handler gl;
        private EGLDisplay dpy; private EGLContext ctx; private EGLConfig cfg; private EGLSurface surf;
        private Painter painter; private Eye eye; private Settings S;
        private int w, h, asked = -1; private boolean visible, running, dirty = true, failed; private volatile boolean dead;
        private long last, next; private long lastTap; private float tapX, tapY;
        private SensorManager sensors; private Sensor tilt; private final float[] rot = new float[9]; private float baseX, baseY; private boolean based;
        private int bad, count; private float good, wait = 1.5f, sum, fast; private int top = 4; private float disp; private final float[] gaps = new float[45];

        @Override public void onCreate(SurfaceHolder holder) {
            super.onCreate(holder); setTouchEventsEnabled(true);
            thread = new HandlerThread("vigil-gl", android.os.Process.THREAD_PRIORITY_DISPLAY); thread.start(); gl = new Handler(thread.getLooper());
            S = new Settings(Settings.tables(VigilWallpaper.this), Settings.load(VigilWallpaper.this)); eye = new Eye(S, System.nanoTime());
            getSharedPreferences(Settings.FILE, 0).registerOnSharedPreferenceChangeListener(this);
            sensors = (SensorManager) getSystemService(SENSOR_SERVICE); tilt = sensors == null ? null : sensors.getDefaultSensor(Sensor.TYPE_GAME_ROTATION_VECTOR);
        }

        @Override public void onSharedPreferenceChanged(SharedPreferences p, String key) {
            final String json = Settings.load(VigilWallpaper.this);
            gl.post(new Runnable() { public void run() {
                Settings n = new Settings(Settings.tables(VigilWallpaper.this), json); n.autoLevel = S.autoLevel;
                if (n.i("gfx") != S.i("gfx") || n.i("fps") != S.i("fps")) { n.autoLevel = 3; top = 4; bad = count = 0; good = sum = 0; wait = 1.5f; }
                S = n; eye.settings(n); dirty = true; asked = -1;
            }});
        }

        @Override public void onSurfaceChanged(final SurfaceHolder holder, int format, final int width, final int height) {
            super.onSurfaceChanged(holder, format, width, height);
            gl.post(new Runnable() { public void run() { w = width; h = height; dirty = true; asked = -1; surface(holder.getSurface()); start(); } });
        }

        @Override public void onSurfaceDestroyed(SurfaceHolder holder) { // wait, so nothing draws to a surface that has gone
            final ConditionVariable done = new ConditionVariable();
            if (gl.post(new Runnable() { public void run() { stop(); dropSurface(); done.open(); } })) done.block(800);
            super.onSurfaceDestroyed(holder);
        }

        @Override public void onVisibilityChanged(final boolean v) {
            gl.post(new Runnable() { public void run() {
                visible = v;
                if (v) { eye.wake(); based = false; if (tilt != null && S.f("ph_tilt") > 0) sensors.registerListener(EyeEngine.this, tilt, SensorManager.SENSOR_DELAY_GAME, gl); start(); }
                else { stop(); if (tilt != null) sensors.unregisterListener(EyeEngine.this); }
            }});
        }

        @Override public void onDestroy() {
            dead = true; getSharedPreferences(Settings.FILE, 0).unregisterOnSharedPreferenceChangeListener(this);
            gl.post(new Runnable() { public void run() {
                stop(); if (tilt != null) sensors.unregisterListener(EyeEngine.this); dropSurface();
                if (ctx != null) { EGL14.eglDestroyContext(dpy, ctx); ctx = null; }
                if (dpy != null) { EGL14.eglReleaseThread(); }
            }});
            thread.quitSafely(); super.onDestroy();
        }

        // ---- touch: drags move the gaze, taps change the eye
        @Override public void onTouchEvent(final MotionEvent e) {
            final int a = e.getActionMasked(); final float x = e.getX(), y = e.getY(); final long t = e.getEventTime();
            if (a == MotionEvent.ACTION_DOWN || a == MotionEvent.ACTION_MOVE) gl.post(new Runnable() { public void run() {
                if (painter == null || !painter.ok) return; float[] p = painter.toEye(S, x, y); eye.look(p[0], p[1]);
                if (a != MotionEvent.ACTION_DOWN || S.i("ph_tap") != 1) return;
                float slop = 60 * getResources().getDisplayMetrics().density;
                if (t - lastTap < 320 && Math.hypot(x - tapX, y - tapY) < slop) { eye.tap(p[0], p[1]); lastTap = 0; } else { lastTap = t; tapX = x; tapY = y; }
            }});
        }

        @Override public Bundle onCommand(String action, final int x, final int y, int z, Bundle extras, boolean result) {
            if (WallpaperManager.COMMAND_TAP.equals(action)) gl.post(new Runnable() { public void run() {
                if (painter == null || !painter.ok || S.i("ph_tap") != 0) return; float[] p = painter.toEye(S, x, y); eye.tap(p[0], p[1]);
            }});
            return super.onCommand(action, x, y, z, extras, result);
        }

        // ---- tilt: the eye keeps looking at you, measured from however the phone is usually held
        @Override public void onSensorChanged(SensorEvent e) {
            SensorManager.getRotationMatrixFromVector(rot, e.values); 
            // rot[6..8] is "up" as the phone sees it. This stays steady even when the phone is held upright
            float rx = rot[6], ry = -(float) Math.atan2(rot[8], rot[7]); if (!based) { baseX = rx; baseY = ry; based = true; }
            float dx = rx - baseX, dy = wrap(ry - baseY); baseX += dx * .006f; baseY = wrap(baseY + dy * .006f);
            eye.tiltX = Eye.clamp(dx, -.8f, .8f); eye.tiltY = Eye.clamp(dy, -.8f, .8f);
        }
        private float wrap(float a) { while (a > Math.PI) a -= 2 * Math.PI; while (a < -Math.PI) a += 2 * Math.PI; return a; }
        @Override public void onAccuracyChanged(Sensor s, int a) { }

        // ---- OpenGL
        private void surface(Surface s) {
            try {
                if (dpy == null) {
                    dpy = EGL14.eglGetDisplay(EGL14.EGL_DEFAULT_DISPLAY); int[] v = new int[2]; EGL14.eglInitialize(dpy, v, 0, v, 1);
                    EGLConfig[] c = new EGLConfig[1]; int[] n = new int[1];
                    EGL14.eglChooseConfig(dpy, new int[]{EGL14.EGL_RED_SIZE, 8, EGL14.EGL_GREEN_SIZE, 8, EGL14.EGL_BLUE_SIZE, 8, EGL14.EGL_RENDERABLE_TYPE, EGLExt.EGL_OPENGL_ES3_BIT_KHR, EGL14.EGL_NONE}, 0, c, 0, 1, n, 0);
                    cfg = c[0]; ctx = EGL14.eglCreateContext(dpy, cfg, EGL14.EGL_NO_CONTEXT, new int[]{EGL14.EGL_CONTEXT_CLIENT_VERSION, 3, EGL14.EGL_NONE}, 0);
                }
                dropSurface(); surf = EGL14.eglCreateWindowSurface(dpy, cfg, s, new int[]{EGL14.EGL_NONE}, 0); EGL14.eglMakeCurrent(dpy, surf, surf, ctx);
                if (painter == null) painter = new Painter(Settings.asset(VigilWallpaper.this, "scene.glsl"), Settings.asset(VigilWallpaper.this, "ascii.glsl"));
            } catch (RuntimeException e) { failed = true; Log.e("Vigil", "Could not start OpenGL", e); }
        }
        private void dropSurface() {
            if (surf == null) return; EGL14.eglMakeCurrent(dpy, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_CONTEXT); EGL14.eglDestroySurface(dpy, surf); surf = null;
        }

        /** Android threw the graphics context away (it can after sleep or a driver restart), so build everything again. */
        private void again() {
            Surface s = getSurfaceHolder().getSurface(); dropSurface(); EGL14.eglDestroyContext(dpy, ctx); ctx = null; dpy = null; painter = null; dirty = true;
            if (s != null && s.isValid()) surface(s); if (surf == null || failed) stop();
        }

        // ---- frames
        private void start() { if (running || !visible || surf == null || failed) return; running = true; last = next = 0; Choreographer.getInstance().postFrameCallback(this); }
        private void stop() { running = false; Choreographer.getInstance().removeFrameCallback(this); }

        private boolean saver; private long saverAt;
        private int limit(long t) {
            if (saverAt == 0 || t - saverAt > 2000000000L) { saverAt = t; PowerManager pm = (PowerManager) getSystemService(POWER_SERVICE); saver = pm != null && pm.isPowerSaveMode(); }
            int c = S.fps.optInt(S.i("fps"));
            boolean rest = S.on("gfx_idle") && eye.resting() && Math.hypot(eye.tiltX, eye.tiltY) < .06, save = S.on("ph_saver") && saver;
            return rest || save ? (c == 0 ? 30 : Math.min(c, 30)) : c;
        }

        @Override public void doFrame(long t) {
            if (!running || dead) return; Choreographer.getInstance().postFrameCallback(this);
            int cap = limit(t); if (cap != asked) { asked = cap; hint(cap); }
            if (cap > 0) { long step = 1000000000L / cap; if (t < next - 1000000) return; next = Math.max(next + step, t - step + 1000000); if (next < t) next = t; }
            float gap = last == 0 ? .016f : (t - last) / 1e9f; last = t;
            if (S.i("gfx") == 0) adapt(gap, cap);
            try {
                if (dirty) { painter.layout(S, w, h); dirty = false; }
                eye.update(Math.min(.05f, gap), painter.posY(S)); painter.draw(eye);
                if (!EGL14.eglSwapBuffers(dpy, surf)) { int err = EGL14.eglGetError(); Log.w("Vigil", "swap failed " + err); if (err == EGL14.EGL_CONTEXT_LOST) again(); }
            } catch (RuntimeException e) { Log.e("Vigil", "Drawing stopped", e); failed = true; stop(); }
        }

        /** Ask for a display mode that suits the limit. Surface.setFrameRate exists from Android 11. */
        private void hint(int cap) {
            if (Build.VERSION.SDK_INT < 30) return;
            try { Surface.class.getMethod("setFrameRate", float.class, int.class).invoke(getSurfaceHolder().getSurface(), cap == 0 ? 120f : (float) cap, 0); } catch (Exception e) { Log.w("Vigil", "No frame rate hint", e); }
        }

        /** Auto quality: the same rules as the PC version. */
        private void adapt(float gap, int cap) {
            if (gap > .4f || cap == 30 && S.fps.optInt(S.i("fps")) != 30) { count = 0; sum = 0; return; }
            if ((wait -= gap) > 0) return; gaps[count++] = gap; sum += gap; if (count < 45) return;
            Arrays.sort(gaps); fast = gaps[9]; float mean = sum / 45; count = 0; sum = 0; disp = disp == 0 ? fast : Math.min(disp, fast);
            float want = Math.max(cap > 0 ? 1f / cap : 0, disp), floor = new float[]{0, 0, .020f, .011f, 0}[S.autoLevel];
            if (mean > Math.max(want * 1.22f, floor)) { good = 0; if (++bad >= 2 && S.autoLevel > 1) { top = --S.autoLevel; bad = 0; wait = 1.2f; dirty = true; } }
            else { bad = 0; if ((good += mean * 45) > 15 && S.autoLevel < top) { S.autoLevel++; good = 0; wait = 1.2f; dirty = true; } }
        }
    }
}
