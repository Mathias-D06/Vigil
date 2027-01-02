package app.vigil.eye;
import org.json.*; import java.nio.file.*;
/** The phone app's behaviour on an ordinary computer: long running, switched-off eyes, odd settings. */
public class EyeTest {
    static int bad; static void check(boolean ok, String s) { System.out.println((ok ? "ok   " : "FAIL ") + s); if (!ok) bad++; }
    public static void main(String[] a) throws Exception {
        JSONObject t = new JSONObject(new String(Files.readAllBytes(Paths.get("android/assets/tables.json")), "UTF-8"));
        Eye e = new Eye(new Settings(t, "{}"), 1); double real = 0; int blinks = 0; boolean shut = false; double from = 0, want = 0;
        for (long i = 0; i < 5L * 86400 * 60; i++) { e.update(1 / 60f, 0, .8f, 1.7f); real += 1 / 60.0; if (real > 4.9 * 86400) { if (from == 0) { from = e.now; want = real; } boolean c = e.open < .05f; if (c && !shut) blinks++; shut = c; } }
        check(Math.abs((e.now - from) / (real - want) - 1) < .01 && blinks > 1000, "after 5 days of screen time the clock is right, " + blinks + " blinks"); check(e.ph < 3800 && e.gt < 3800, "phase stays small");
        boolean seen = false; for (int k = 0; k < 40; k++) { Eye q = new Eye(new Settings(t, "{\"dial_on\":false,\"chip_on\":false}"), k); for (int i = 0; i < 900; i++) { if (i == 300 || i == 315 || i == 330) q.tap(0, 0); q.update(1 / 60f, 0, .8f, 1.7f); seen |= q.form == 1 || q.form == 2; } } check(!seen, "storm skips eyes that are switched off");
        Settings s = new Settings(t, "{\"density\":0,\"scale\":0,\"gfx\":99,\"form\":77,\"theme\":\"red\",\"iris_pupil\":-4}"); check(s.f("density") >= 100 && s.f("scale") >= 40 && s.i("gfx") <= 5 && s.i("form") <= 5, "odd values held in range"); s.q("gfx_scale"); new Eye(s, 1).update(.016f, 0, .8f, 1.7f);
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
        check(lw.i("bg_style") == 7 && lw.i("cursor_fx") == 0 && lw.i("companion") == 4, "Living Worlds keys clamped");
        Eye dr = new Eye(new Settings(t, "{\"world\":1,\"companion\":1}"), 1); double bend = 0;
        for (int i = 0; i < 3600; i++) { dr.look(.4f + (i & 1) * .01f, .1f); dr.update(1 / 60f, 0, .8f, 1.7f); if (i > 300) for (int k = 2; k < 16; k++) { float[] j = dr.spine[k - 2], m = dr.spine[k - 1], n = dr.spine[k]; double d = Math.atan2(j[1] - m[1], j[0] - m[0]) - Math.atan2(m[1] - n[1], m[0] - n[0]); bend = Math.max(bend, Math.abs(Math.IEEEremainder(d, Math.PI * 2))); } }
        check(bend > .2 && bend < .43, "circling a still finger the dragon curls without folding (" + Math.round(Math.toDegrees(bend)) + " degrees)");
        for (int k = 1; k <= 4; k++) { // three hours at triple speed on an upright phone
            Eye w = new Eye(new Settings(t, "{\"world\":1,\"world_speed\":300,\"companion\":" + k + "}"), k); boolean fine = true; float far = 0;
            for (int i = 0; i < 3 * 3600 * 30; i++) { if (i % 9000 == 0) w.tap((float) Math.sin(i * .7) * .8f, (float) Math.cos(i * .3) * 1.7f); w.update(1 / 30f, 0, .8f, 1.7f); for (float[] n : w.spine) { float v = n[0] + n[1] + n[2] + n[3]; fine &= !Float.isNaN(v) && !Float.isInfinite(v); far = Math.max(far, Math.max(Math.abs(n[0]) / w.ex, Math.abs(n[1]) / w.ey)); } }
            check(fine && far < 3.8f, "creature " + k + " stays whole and near the screen for three hours (" + far + ")");
        }
        Eye sc = new Eye(new Settings(t, "{\"world\":7,\"companion\":4}"), 5); for (int i = 0; i < 60; i++) sc.update(1 / 60f, 0, .8f, 1.7f); int was = sc.form; for (int i = 0; i < 4; i++) sc.tap(0, 0); sc.update(1 / 60f, 0, .8f, 1.7f);
        check(!sc.eyeOn && sc.form == was && sc.pending < 0 && sc.storm == 0 && sc.spine[9][2] > .5f, "with the eye away a tap makes the scorpion strike and changes no eye");
        sc.settings(new Settings(t, "{\"world\":7,\"companion\":4,\"eye_show\":true}")); sc.tap(0, 0); check(sc.eyeOn && sc.pending >= 0, "with the eye back, a tap changes it again");
        for (float hz : new float[]{30, 60, 240}) for (int every = 1; every < 3; every++) for (float speed : new float[]{1, 3}) { // the same stroke over a dandelion, on slow and fast displays
            Eye k = new Eye(new Settings(t, "{\"world\":6,\"bg_style\":6}"), 6); k.nextPuff = 99; k.update(1 / hz, 0, .8f, 1.7f); float x = k.heads[1][0] * k.ex, y = k.heads[1][1] * k.ey; k.look((x - .6f) * k.wu, y * k.wu); k.update(1 / hz, 0, .8f, 1.7f); k.puffs[1][3] = 1; k.puffs[1][2] = -1; boolean gone = false;
            int n = 0; for (float at = -.6f; at < .6f; at += speed / hz) { if (n++ % every == 0) k.look((x + at) * k.wu, y * k.wu); k.update(1 / hz, 0, .8f, 1.7f); gone |= k.puffs[1][2] >= 0; }
            check(gone == speed > 2, (speed > 2 ? "a quick" : "a slow") + " stroke at " + (int) hz + " Hz, finger every " + every + ", " + (speed > 2 ? "blows" : "leaves") + " the seeds");
        }
        Eye d = new Eye(new Settings(t, "{\"world\":6,\"bg_style\":6,\"cursor_fx\":3}"), 6); d.update(1 / 60f, 0, .8f, 1.7f); d.tap(d.heads[1][0] * d.ex * d.wu, d.heads[1][1] * d.ey * d.wu); boolean blown = d.puffs[1][3] == 0 && d.puffs[1][2] == 0 && d.puffs[0][3] == 1, seeds = d.parts[0][4] > 0;
        for (int i = 0; i < 540; i++) { d.nextPuff = 99; d.update(1 / 60f, 0, .8f, 1.7f); } check(blown && seeds && d.puffs[1][3] == 1, "a tap blows one dandelion and it grows back in nine seconds");
        Settings gal = new Settings(t, "{\"eye\":3}"); Eye pk = new Eye(gal, 1); check(pk.form == 3, "starts with the eye picked in the settings");
        pk.settings(new Settings(t, "{\"eye\":1}")); for (int i = 0; i < 60; i++) pk.update(1 / 60f, 0, .8f, 1.7f); check(pk.form == 1, "picking another moves to it");
        pk.tap(0, 0); for (int i = 0; i < 60; i++) pk.update(1 / 60f, 0, .8f, 1.7f); int tapped = pk.form; pk.settings(new Settings(t, "{\"eye\":1,\"bright\":15}")); for (int i = 0; i < 60; i++) pk.update(1 / 60f, 0, .8f, 1.7f); check(tapped != 1 && pk.form == tapped, "an unrelated slider keeps the eye you tapped to");
        check(new Eye(new Settings(t, "{\"eye\":3,\"form\":2}"), 1).form == 1 && new Settings(t, "{\"eye\":99}").eye == 4 && new Settings(t, "{\"eye\":\"x\"}").eye == 0, "always show this eye still wins, and rubbish is held in range");
        Eye sw = new Eye(new Settings(t, "{}"), 2); sw.touchDown(0, 0); sw.pageSwipe(0f); sw.pageSwipe(0.5f); for (int i = 0; i < 6; i++) sw.update(1 / 60f, 0, .8f, 1.7f);
        check(sw.yaw > 0.05f, "pageSwipe shifts yaw even after touchDown (" + sw.yaw + ")");
        sw.wake(); sw.pageSwipe(0.0f); sw.update(1 / 60f, 0, .8f, 1.7f);
        check(sw.swipeOff == 0, "wake clears swipeOff and lastPageOff (" + sw.swipeOff + ")");
        check(!new Settings(t, "{}").on("gfx_idle"), "gfx_idle defaults to off");
        check(Update.newer("v1.5.0", "1.4.0") && Update.newer("1.10.0", "1.9.9") && !Update.newer("1.4.0", "1.4.0") && !Update.newer("v1.3.9", "1.4.0") && !Update.newer("1.5", "1.4.0") && !Update.newer("1.5.0-beta", "1.4.0") && !Update.newer("99999999999.0.0", "1.4.0"), "only a higher version number is newer");
        String file = Update.HOME + "download/v1.5.0/Vigil.apk", rel = new JSONObject().put("tag_name", "v1.5.0").put("html_url", Update.HOME + "tag/v1.5.0").put("assets", new JSONArray().put(5).put(new JSONObject().put("name", "Vigil.exe").put("browser_download_url", "x")).put(new JSONObject().put("name", "Vigil.apk").put("browser_download_url", file))).toString(); Update u = Update.read(rel, "1.4.0");
        check(u != null && u.version.equals("1.5.0") && u.file.equals(file) && u.page.equals(Update.HOME + "tag/v1.5.0") && Update.read(rel, "1.5.0") == null, "a newer release is read, the same one is not");
        check(Update.read(new JSONObject(rel).put("html_url", "https://example.com/").toString(), "1.4.0") == null && Update.read(new JSONObject(rel).put("html_url", Update.HOME + "../../evil/repo/releases/tag/v1.5.0").toString(), "1.4.0") == null && Update.read(new JSONObject(rel).put("prerelease", true).toString(), "1.4.0") == null && Update.read(new JSONObject(rel).put("assets", new JSONArray()).toString(), "1.4.0") == null && Update.read("<html>", "1.4.0") == null && Update.read("", "1.4.0") == null, "other pages, path traversal, test releases and nonsense are ignored");
        System.out.println(bad + " failed"); if (bad > 0) System.exit(1);
    }
}
