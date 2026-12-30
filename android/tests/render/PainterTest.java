package app.vigil.eye;
import android.opengl.GLES30; import java.awt.image.BufferedImage; import java.io.File; import java.nio.file.*; import java.util.*; import org.json.*;
/** Draws with the phone's real Painter on an ordinary computer, checks the pictures and saves them. Arguments: width, height, folder, then the settings to draw as name=json. */
public class PainterTest {
    static int bad; static void check(boolean ok, String s) { System.out.println((ok ? "ok   " : "FAIL ") + s); if (!ok) bad++; }
    static String read(String n) throws Exception { return new String(Files.readAllBytes(Paths.get("android/assets/" + n)), "UTF-8"); }
    public static void main(String[] a) throws Exception {
        int w = Integer.parseInt(a[0]), h = Integer.parseInt(a[1]); JSONObject t = new JSONObject(read("tables.json")); GLES30.window(w, h); Painter p = new Painter(read("scene.glsl"), read("cells.glsl"), read("bloom.glsl"), read("compose.glsl"));
        for (int i = 3; i < a.length; i++) {
            String name = a[i].substring(0, a[i].indexOf('=')); Settings s = new Settings(t, a[i].substring(name.length() + 1)); Eye e = new Eye(s, 3); p.layout(s, w, h); float z = p.size(s), hw = p.W / 2f / z, hh = p.H / 2f / z;
            for (int f = 0; f < 420; f++) { if (name.endsWith("tap") && f == 395) e.tap(.2f, hh * .2f); e.update(1 / 60f, p.posY(s), hw, hh); if (f > 414) p.draw(e); }
            BufferedImage b = GLES30.picture(w, h); int lit = 0; for (int y = 0; y < h; y += 3) for (int x = 0; x < w; x += 3) { int c = b.getRGB(x, y); if (Math.max(c >> 16 & 255, Math.max(c >> 8 & 255, c & 255)) > 60) lit++; } float share = lit * 900f / (w * h);
            int err = GLES30.glGetError(); check(err == 0 && share > .6f && share < 80, String.format("%s: %dx%d, %dx%d characters, %.1f%% lit, error %d", name, p.W, p.H, p.cols, p.rows, share, err)); javax.imageio.ImageIO.write(b, "png", new File(a[2], name + ".png"));
        }
        Settings s = new Settings(t, "{\"world\":1,\"bg_style\":1}"); Eye e = new Eye(s, 3); p.layout(s, w, h); float z = p.size(s); // more scenes than Painter keeps: the oldest are thrown away and built again
        for (int i = 0; i < 15; i++) { e.settings(new Settings(t, "{\"world\":1,\"bg_style\":" + i % 8 + ",\"companion\":" + i / 8 + "}")); e.update(1 / 60f, p.posY(s), p.W / 2f / z, p.H / 2f / z); p.draw(e); }
        e.settings(s); e.update(1 / 60f, p.posY(s), p.W / 2f / z, p.H / 2f / z); p.draw(e); BufferedImage v = GLES30.picture(w, h); int lit = 0; for (int y = 0; y < h; y += 3) for (int x = 0; x < w; x += 3) if ((v.getRGB(x, y) >> 8 & 255) > 60) lit++; int g = GLES30.glGetError(); check(g == 0 && lit > 0, "a scene that was thrown away is built again, error " + g);
        for (int q : GLES30.SET.keySet()) check(GLES30.unset(q).isEmpty(), "every value shader " + q + " needs is given to it " + GLES30.unset(q)); System.out.println(bad + " failed"); System.exit(bad > 0 ? 1 : 0);
    }
}
