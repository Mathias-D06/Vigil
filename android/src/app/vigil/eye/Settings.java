package app.vigil.eye;

import android.content.Context;
import org.json.*;
import java.io.*;
import java.util.HashMap;

/** Everything the configurator can change, with the same names and defaults as the PC version. */
final class Settings {
    static final String FILE = "vigil", KEY = "settings", CLEAR = "clear", STAMP = "stamp";
    private static JSONObject tables;
    final JSONObject def, lim, look, walk, level[] = new JSONObject[5];
    final JSONArray sets, themes, fps, keys, heads;
    private final JSONObject user;
    private final HashMap<String, Float> fCache = new HashMap<>(), rCache = new HashMap<>();
    final String[] styleKey = new String[5], colorKey = new String[5], speedKey = new String[5], onKey = new String[5];
    final float[][] col = new float[7][9];
    int autoLevel = 3;
    final int eye; // the one last picked in the settings page

    static synchronized JSONObject tables(Context c) {
        if (tables == null) try { tables = new JSONObject(asset(c, "tables.json")); } catch (JSONException e) { throw new RuntimeException(e); }
        return tables;
    }

    static String asset(Context c, String name) {
        try (InputStream in = c.getAssets().open(name)) {
            ByteArrayOutputStream o = new ByteArrayOutputStream(); byte[] b = new byte[16384];
            for (int n; (n = in.read(b)) > 0; ) o.write(b, 0, n);
            return o.toString("UTF-8");
        } catch (IOException e) { throw new RuntimeException(e); }
    }

    static String load(Context c) { return c.getSharedPreferences(FILE, 0).getString(KEY, "{}"); }

    Settings(JSONObject t, String json) {
        JSONObject u; try { u = new JSONObject(json); } catch (JSONException e) { u = new JSONObject(); }
        user = u; eye = Math.max(0, Math.min(4, Math.round(num(u.opt("eye"))))); def = t.optJSONObject("def"); lim = t.optJSONObject("lim"); sets = t.optJSONArray("sets"); themes = t.optJSONArray("themes");
        fps = t.optJSONArray("fps"); keys = t.optJSONArray("keys"); heads = t.optJSONArray("heads"); walk = t.optJSONObject("walk");
        for (int k = 0; k < 5; k++) { String p = keys.optString(k); styleKey[k] = p + "_style"; colorKey[k] = p + "_color"; speedKey[k] = p + "_speed"; onKey[k] = p + "_on"; }
        look = t.optJSONArray("looks").optJSONObject(i("look"));
        for (int n = 1; n < 5; n++) level[n] = t.optJSONArray("levels").optJSONObject(n);
        for (int n = 0; n < 7; n++) {
            JSONObject th = themes.optJSONObject(n); int k = 0;
            for (String part : new String[]{"a", "b", "w"}) {
                float[] hex = n == 6 ? hex(s("cust_" + part)) : null; JSONArray v = th.optJSONArray(part);
                for (int q = 0; q < 3; q++) col[n][k++] = hex != null ? hex[q] : (float) v.optDouble(q);
            }
        }
    }

    private static float[] hex(String h) {
        if (h == null) return null;
        h = h.trim();
        if (h.length() == 7 && h.charAt(0) == '#') {
            for (int i = 1; i < 7; i++) if (Character.digit(h.charAt(i), 16) < 0) return null;
            int v = Integer.parseInt(h.substring(1), 16);
            return new float[]{(v >> 16 & 255) / 255f, (v >> 8 & 255) / 255f, (v & 255) / 255f};
        }
        String[] p = h.split("\\s+");
        if (p.length != 3) return null;
        float[] o = new float[3];
        try {
            for (int i = 0; i < 3; i++) {
                float v = Float.parseFloat(p[i]);
                if (Float.isNaN(v) || Float.isInfinite(v)) return null;
                o[i] = Math.max(0f, Math.min(1f, v));
            }
            return o;
        } catch (NumberFormatException e) { return null; }
    }

    private Object raw(String k) { Object o = user.opt(k); return o == null || o == JSONObject.NULL ? def.opt(k) : o; }
    static float num(Object o) { return o instanceof Number ? ((Number) o).floatValue() : o instanceof Boolean ? ((Boolean) o ? 1 : 0) : 0; }
    /** Held to the slider's own range, so an odd code can't break anything. */
    float f(String k) {
        Float c = fCache.get(k); if (c != null) return c;
        float v = num(raw(k)); JSONArray l = lim.optJSONArray(k);
        float out = l == null ? v : Math.max((float) l.optDouble(0), Math.min((float) l.optDouble(1), Float.isNaN(v) ? 0 : v));
        fCache.put(k, out); return out;
    }
    int i(String k) { return Math.round(f(k)); }
    boolean on(String k) { return f(k) > .5f; }
    String s(String k) { Object o = raw(k); return o == null ? "" : o.toString(); }
    /** A look setting: a chosen ready-made look comes first. */
    float r(String k) {
        Float c = rCache.get(k); if (c != null) return c;
        float out = look != null && look.has(k) ? num(look.opt(k)) : f(k);
        rCache.put(k, out); return out;
    }
    int level() { int g = i("gfx"); return g == 0 ? autoLevel : g; }
    /** A graphics setting: the quality preset comes first. */
    float q(String k) { int l = level(); return l == 5 ? f(k) : num(level[l].opt(k)); }
    String key(int form) { return keys.optString(form); }
}
