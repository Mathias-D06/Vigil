package app.vigil.eye;

import org.json.*;
import java.io.*;
import java.net.*;

/** Asks GitHub whether a newer Vigil is out. It sends nothing about the person or the phone, and installs nothing itself. */
final class Update {
    static final String API = "https://api.github.com/repos/Mathias-D06/Vigil/releases/latest", HOME = "https://github.com/Mathias-D06/Vigil/releases/";
    final String version, page, file;
    private Update(String version, String page, String file) { this.version = version; this.page = page; this.file = file; }

    /** "1.4.0" or "v1.4.0", and nothing else. Null if it is not a version. */
    static int[] parts(String s) {
        if (s == null || !s.matches("v?\\d{1,5}\\.\\d{1,5}\\.\\d{1,5}")) return null;
        String[] p = (s.charAt(0) == 'v' ? s.substring(1) : s).split("\\."); return new int[]{Integer.parseInt(p[0]), Integer.parseInt(p[1]), Integer.parseInt(p[2])};
    }
    static boolean newer(String a, String b) {
        int[] x = parts(a), y = parts(b); if (x == null || y == null) return false;
        for (int k = 0; k < 3; k++) if (x[k] != y[k]) return x[k] > y[k];
        return false;
    }
    static boolean safeUrl(String url) {
        if (url == null || !url.startsWith(HOME)) return false;
        String low = url.toLowerCase(java.util.Locale.ROOT);
        if (low.contains("..") || low.contains("%2e") || low.contains("\\")) return false;
        try {
            URI u = new URI(url);
            return "https".equals(u.getScheme()) && "github.com".equals(u.getHost()) && u.getUserInfo() == null && u.getPort() == -1
                && u.normalize().getPath() != null && u.normalize().getPath().startsWith("/Mathias-D06/Vigil/releases/");
        } catch (URISyntaxException e) { return false; }
    }
    /** What GitHub says about the latest release. Null unless it is newer than this one and comes from Vigil's own page. */
    static Update read(String body, String mine) {
        try {
            JSONObject j = new JSONObject(body); String tag = j.optString("tag_name"), page = j.optString("html_url"), file = ""; JSONArray a = j.optJSONArray("assets");
            if (j.optBoolean("draft") || j.optBoolean("prerelease") || !newer(tag, mine) || a == null) return null;
            for (int i = 0; i < a.length(); i++) { JSONObject x = a.optJSONObject(i); if (x != null && "Vigil.apk".equals(x.optString("name"))) file = x.optString("browser_download_url"); }
            return safeUrl(page) && safeUrl(file) ? new Update(tag.startsWith("v") ? tag.substring(1) : tag, page, file) : null;
        } catch (JSONException e) { return null; }
    }
    static Update look(String mine) throws IOException {
        HttpURLConnection c = (HttpURLConnection) new URL(API).openConnection(); c.setInstanceFollowRedirects(false); c.setConnectTimeout(10000); c.setReadTimeout(10000); c.setRequestProperty("User-Agent", "Vigil");
        try {
            if (c.getResponseCode() != HttpURLConnection.HTTP_OK) throw new IOException("HTTP " + c.getResponseCode());
            try (InputStream in = c.getInputStream()) {
                ByteArrayOutputStream o = new ByteArrayOutputStream(); byte[] b = new byte[16384];
                for (int n; (n = in.read(b)) > 0; ) { o.write(b, 0, n); if (o.size() > 1 << 20) return null; }
                return read(o.toString("UTF-8"), mine);
            }
        } finally { c.disconnect(); }
    }
}
