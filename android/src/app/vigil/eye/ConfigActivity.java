package app.vigil.eye;

import android.app.*;
import android.content.*;
import android.graphics.Color;
import android.os.Bundle;
import android.view.*;
import android.webkit.*;
import android.widget.Toast;

/** The configurator: the same page as the web version, saving straight into the wallpaper. */
public final class ConfigActivity extends Activity implements SharedPreferences.OnSharedPreferenceChangeListener {
    private WebView web;

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b); web = new WebView(this); web.setBackgroundColor(Color.parseColor("#04080a")); web.setOverScrollMode(View.OVER_SCROLL_NEVER); web.setFitsSystemWindows(true);
        WebSettings s = web.getSettings(); s.setJavaScriptEnabled(true); s.setDomStorageEnabled(true); s.setAllowContentAccess(false); s.setBlockNetworkLoads(true);
        web.addJavascriptInterface(new Bridge(), "VigilApp"); setContentView(web); web.loadUrl("file:///android_asset/index.html");
        getSharedPreferences(Settings.FILE, 0).registerOnSharedPreferenceChangeListener(this);
    }
    @Override protected void onResume() { super.onResume(); web.onResume(); }
    @Override protected void onPause() { web.onPause(); super.onPause(); }
    @Override protected void onDestroy() { getSharedPreferences(Settings.FILE, 0).unregisterOnSharedPreferenceChangeListener(this); web.destroy(); super.onDestroy(); }
    /** The wallpaper leaves its figures just after this page has covered it. */
    @Override public void onSharedPreferenceChanged(SharedPreferences p, String key) { if (Settings.RAN.equals(key)) web.evaluateJavascript("window.onRan&&onRan()", null); }

    final class Bridge {
        @JavascriptInterface public String load() { return Settings.load(ConfigActivity.this); }
        @JavascriptInterface public void save(String json) { save(json, 0); }
        @JavascriptInterface public void save(String json, int clear) { Settings.save(ConfigActivity.this, json, clear); }
        /** The fastest this screen goes, and how the wallpaper ran the last time it was on screen (null before that). */
        @JavascriptInterface public String status() {
            Display d = getWindowManager().getDefaultDisplay(); float hz = d.getRefreshRate(); for (Display.Mode m : d.getSupportedModes()) hz = Math.max(hz, m.getRefreshRate());
            return "{\"hz\":" + Math.round(hz) + ",\"ran\":" + getSharedPreferences(Settings.FILE, 0).getString(Settings.RAN, "null") + "}";
        }
        @JavascriptInterface public void copy(String t) { ((ClipboardManager) getSystemService(CLIPBOARD_SERVICE)).setPrimaryClip(ClipData.newPlainText("Vigil", t)); }
        @JavascriptInterface public void apply() { runOnUiThread(new Runnable() { public void run() {
            try { startActivity(new Intent(WallpaperManager.ACTION_CHANGE_LIVE_WALLPAPER).putExtra(WallpaperManager.EXTRA_LIVE_WALLPAPER_COMPONENT, new ComponentName(ConfigActivity.this, VigilWallpaper.class))); }
            catch (ActivityNotFoundException e) {
                try { startActivity(new Intent(WallpaperManager.ACTION_LIVE_WALLPAPER_CHOOSER)); }
                catch (ActivityNotFoundException e2) { Toast.makeText(ConfigActivity.this, "Open your phone's wallpaper settings and pick Vigil under Live wallpapers", Toast.LENGTH_LONG).show(); }
            }
        }}); }
    }
}
