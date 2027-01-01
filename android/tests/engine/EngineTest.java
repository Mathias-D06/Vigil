package app.vigil.eye;
import android.content.*; import android.hardware.SensorManager; import android.os.PowerManager; import android.service.wallpaper.WallpaperService; import android.view.Choreographer; import org.json.JSONObject;
/** The real wallpaper service on a pretend phone: battery saver, the figures for the settings page, and saves from older versions. */
public class EngineTest {
    static int bad; static long t = 1000000000L; static WallpaperService app = new VigilWallpaper(); static final Prefs P = Context.prefs;
    static void check(boolean ok, String s) { System.out.println((ok ? "ok   " : "FAIL ") + s); if (!ok) bad++; }
    static int run(double seconds, int hz) { int was = Painter.drawn; for (int i = 0; i < seconds * hz; i++) { t += 1000000000L / hz; Choreographer c = Choreographer.getInstance(); Choreographer.FrameCallback f = c.next; c.next = null; if (f != null) f.doFrame(t); } return Painter.drawn - was; }
    static void saver(boolean on) { PowerManager.saving = on; Context.receiver.onReceive(app, null); }
    static WallpaperService.Engine show(boolean preview) { WallpaperService.Engine e = app.onCreateEngine(); e.preview = preview; e.onCreate(e.getSurfaceHolder()); e.onSurfaceChanged(e.getSurfaceHolder(), 1, 1080, 2400); e.onVisibilityChanged(true); return e; }
    static JSONObject ran() throws Exception { return new JSONObject(P.getString(Settings.RAN, "{}")); }
    static boolean asleep() { return Choreographer.getInstance().next == null; }
    public static void main(String[] a) throws Exception {
        P.m.put(Settings.KEY, "{\"gfx_idle\":true,\"fps\":1,\"ph_saver\":true,\"density\":300}"); // saved by 1.2.1
        WallpaperService.Engine e = show(false); JSONObject o = new JSONObject(P.getString(Settings.KEY, ""));
        check(!o.getBoolean("gfx_idle") && o.getInt("density") == 300, "an older save goes to full speed, and keeps the rest");
        check(Math.abs(run(20, 120) - 1200) < 5, "and holds 60 fps after 20 seconds alone"); saver(true); int n = run(10, 120); check(Math.abs(n - 300) < 5, "a saved 'on' still means 30 fps in battery saver (" + n / 10 + ")");
        e.onVisibilityChanged(false); check(ran().getInt("fps") == 30 && ran().getInt("why") == 1 && asleep(), "and the settings page is told so " + ran()); saver(false); check(run(2, 120) == 0, "battery saver changing wakes nothing while hidden");
        Settings.save(app, "{\"gfx_idle\":true,\"fps\":1}", 0); e.onVisibilityChanged(true); run(20, 120); n = run(5, 120); check(new JSONObject(Settings.load(app)).getBoolean("gfx_idle") && Math.abs(n - 150) < 5, "switched on again by hand, the idle drop stays on (" + n / 5 + ")");
        e.onVisibilityChanged(false); check(ran().getInt("why") == 3, "and is given as the reason");
        Settings.save(app, "{\"fps\":1,\"ph_saver\":0}", 0); saver(true); e.onVisibilityChanged(true); check(Math.abs(run(10, 120) - 600) < 5, "Carry on ignores battery saver"); e.onVisibilityChanged(false); check(ran().getInt("fps") == 60 && ran().getInt("why") == 0 && ran().getBoolean("auto"), "60 fps is reported " + ran());
        int stuck = 0; float least = 1; Settings.save(app, "{\"fps\":1,\"ph_saver\":2}", 0);
        for (int i = 0; i < 40; i++) { e.onVisibilityChanged(true); run(1 + i * .1, 120); e.onVisibilityChanged(false); e.onVisibilityChanged(true); run(6, 120); if (!asleep()) stuck++; least = Math.min(least, Painter.open); e.onVisibilityChanged(false); }
        check(stuck == 0 && least > .8f, "Pause stops within six seconds, every time with the eye open (" + least + ")");
        e.onVisibilityChanged(true); run(6, 120); check(run(60, 120) == 0 && !SensorManager.on, "then draws nothing and lets go of the tilt sensor"); e.onVisibilityChanged(false); check(ran().getInt("why") == 2, "and the settings page is told so");
        e.onVisibilityChanged(true); run(6, 120); e.onSurfaceChanged(e.getSurfaceHolder(), 1, 2400, 1080); check(run(1, 120) > 20, "turning the phone draws it again"); run(6, 120); Settings.save(app, "{\"fps\":1,\"ph_saver\":2,\"world\":4}", 0); check(run(1, 120) > 20, "so does a new setting"); run(6, 120); check(asleep(), "a living world pauses too");
        Settings.save(app, "{\"fps\":1,\"ph_saver\":2}", 0); run(6, 120); saver(false); check(Math.abs(run(5, 120) - 300) < 5 && SensorManager.on, "charging up starts it again, tilt included"); P.m.remove(Settings.RAN); saver(true); run(1, 120); check(asleep(), "and battery saver pauses it while you watch"); e.onVisibilityChanged(false); check(ran().getInt("why") == 2 , "which the settings page is told, though it paused at once " + ran()); saver(false); e.onVisibilityChanged(true);
        e.onVisibilityChanged(false); String was = P.getString(Settings.RAN, ""); e.onVisibilityChanged(true); run(1, 120); e.onVisibilityChanged(false); check(was.equals(P.getString(Settings.RAN, "")), "a glance under two seconds is not measured");
        e.onDestroy(); check(Context.receiver == null && P.ears.isEmpty(), "nothing is left listening"); P.m.remove(Settings.RAN); e = show(true); run(5, 120); e.onVisibilityChanged(false); check(!P.contains(Settings.RAN), "the preview before it is set is not measured"); e.onDestroy();
        P.m.clear(); Settings.load(app); Settings.save(app, "{\"gfx_idle\":true}", 0); check(new JSONObject(Settings.load(app)).getBoolean("gfx_idle"), "a new install that picks the idle drop keeps it"); P.m.put(Settings.KEY, "{oops"); P.m.remove(Settings.VERSION); check(Settings.load(app).equals("{oops"), "a damaged save does not stop it");
        System.out.println(bad + " failed"); if (bad > 0) System.exit(1);
    }
}
