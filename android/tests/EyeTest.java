package app.vigil.eye;
import org.json.*; import java.nio.file.*;
/** The phone app's behaviour on an ordinary computer: long running, switched-off eyes, odd settings. */
public class EyeTest {
    static int bad; static void check(boolean ok, String s) { System.out.println((ok ? "ok   " : "FAIL ") + s); if (!ok) bad++; }
    public static void main(String[] a) throws Exception {
        JSONObject t = new JSONObject(new String(Files.readAllBytes(Paths.get("android/assets/tables.json")), "UTF-8"));
        Eye e = new Eye(new Settings(t, "{}"), 1); double real = 0; int blinks = 0; boolean shut = false; double from = 0, want = 0;
        for (long i = 0; i < 5L * 86400 * 60; i++) { e.update(1 / 60f, 0); real += 1 / 60.0; if (real > 4.9 * 86400) { if (from == 0) { from = e.now; want = real; } boolean c = e.open < .05f; if (c && !shut) blinks++; shut = c; } }
        check(Math.abs((e.now - from) / (real - want) - 1) < .01 && blinks > 1000, "after 5 days of screen time the clock is right, " + blinks + " blinks"); check(e.ph < 3800 && e.gt < 3800, "phase stays small");
        boolean seen = false; for (int k = 0; k < 40; k++) { Eye q = new Eye(new Settings(t, "{\"dial_on\":false,\"chip_on\":false}"), k); for (int i = 0; i < 900; i++) { if (i == 300 || i == 315 || i == 330) q.tap(0, 0); q.update(1 / 60f, 0); seen |= q.form == 1 || q.form == 2; } } check(!seen, "storm skips eyes that are switched off");
        Settings s = new Settings(t, "{\"density\":0,\"scale\":0,\"gfx\":99,\"form\":77,\"theme\":\"red\",\"iris_pupil\":-4}"); check(s.f("density") >= 100 && s.f("scale") >= 40 && s.i("gfx") <= 5 && s.i("form") <= 5, "odd values held in range"); s.q("gfx_scale"); new Eye(s, 1).update(.016f, 0);
        System.out.println(bad + " failed"); if (bad > 0) System.exit(1);
    }
}
