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
        Settings c = new Settings(t, "{\"cust_a\":\"0.2 0.4 1\",\"cust_b\":\"#3366FF\",\"cust_w\":\"#12345G\"}");
        check(Math.abs(c.col[6][0] - .2f) + Math.abs(c.col[6][1] - .4f) + Math.abs(c.col[6][2] - 1f) < .01f
            && Math.abs(c.col[6][3] - .2f) + Math.abs(c.col[6][4] - .4f) + Math.abs(c.col[6][5] - 1f) < .01f
            && Math.abs(c.col[6][6] - .80f) + Math.abs(c.col[6][7] - .92f) + Math.abs(c.col[6][8] - .90f) < .02f, "hex and \"r g b\" colours read, rubbish ignored");
        Settings c2 = new Settings(t, "{\"cust_a\":\"nan 0 0\"}");
        check(Math.abs(c2.col[6][0] - .10f) + Math.abs(c2.col[6][1] - .86f) + Math.abs(c2.col[6][2] - .66f) < .02f, "non-finite colour ignored");
        Settings st = new Settings(t, "{\"click\":1,\"iris_style\":1}"); Eye stEye = new Eye(st, 1); stEye.tap(0, 0);
        check(stEye.want(0) == 2, "tap moves on to style 2");
        stEye.settings(new Settings(t, "{\"click\":1,\"iris_style\":1,\"bright\":15}"), 0);
        check(stEye.want(0) == 2, "unrelated setting keeps tapped style");
        stEye.settings(new Settings(t, "{\"click\":1,\"iris_style\":1}"), 1);
        check(stEye.want(0) == 1, "picking saved style again restores it");
        stEye.tap(0, 0); stEye.over[3] = 2; stEye.settings(new Settings(t, "{}"), 31);
        check(stEye.want(0) == 0 && stEye.want(3) == 0, "reset clears all tapped styles");
        Settings lw = new Settings(t, "{\"bg_style\":99,\"cursor_fx\":-5,\"companion\":42}");
        check(lw.i("bg_style") == 4 && lw.i("cursor_fx") == 0 && lw.i("companion") == 3, "Living Worlds keys clamped");
        System.out.println(bad + " failed"); if (bad > 0) System.exit(1);
    }
}
