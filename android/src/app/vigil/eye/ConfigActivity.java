package app.vigil.eye;

import android.app.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.net.Uri;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.*;
import android.webkit.*;
import android.widget.Toast;
import java.io.IOException;
import java.lang.ref.WeakReference;

/** The configurator: the same page as the web version, saving straight into the wallpaper. */
public final class ConfigActivity extends Activity implements SharedPreferences.OnSharedPreferenceChangeListener {
    private static final String PAGE = "file:///android_asset/index.html";
    private WebView web;
    private static volatile Update update; // a newer Vigil, once one is known
    private static volatile long looked; // monotonic ms when GitHub last answered

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b); web = new WebView(this); web.setBackgroundColor(Color.parseColor("#04080a")); web.setOverScrollMode(View.OVER_SCROLL_NEVER); web.setFitsSystemWindows(true);
        WebSettings s = web.getSettings(); s.setJavaScriptEnabled(true); s.setDomStorageEnabled(true); s.setAllowContentAccess(false); s.setAllowFileAccess(false); s.setBlockNetworkLoads(true);
        web.setWebViewClient(new WebViewClient() {
            public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return true; }
            @SuppressWarnings("deprecation") @Override public boolean shouldOverrideUrlLoading(WebView v, String url) { return true; }
        });
        web.addJavascriptInterface(new Bridge(), "VigilApp"); setContentView(web); web.loadUrl(PAGE);
        getSharedPreferences(Settings.FILE, 0).registerOnSharedPreferenceChangeListener(this);
    }
    @Override protected void onResume() { super.onResume(); if (web != null) web.onResume(); lookForUpdate(); }
    @Override protected void onPause() { if (web != null) web.onPause(); super.onPause(); }
    @Override protected void onDestroy() {
        getSharedPreferences(Settings.FILE, 0).unregisterOnSharedPreferenceChangeListener(this);
        if (web != null) {
            ViewParent p = web.getParent(); if (p instanceof ViewGroup) ((ViewGroup) p).removeView(web);
            web.removeJavascriptInterface("VigilApp"); web.destroy(); web = null;
        }
        super.onDestroy();
    }
    /** Once a day at most, and only while this page is open: the wallpaper itself never goes online. */
    private void lookForUpdate() {
        long now = SystemClock.elapsedRealtime(); if (looked != 0 && now - looked < 86400000L) return; looked = now;
        final String mine;
        try { mine = getPackageManager().getPackageInfo(getPackageName(), 0).versionName; } catch (PackageManager.NameNotFoundException e) { looked = 0; return; }
        final WeakReference<ConfigActivity> ref = new WeakReference<>(this);
        new Thread(new Runnable() { public void run() {
            try {
                update = Update.look(mine);
                final ConfigActivity a = ref.get();
                if (a != null && !a.isDestroyed()) a.runOnUiThread(new Runnable() { public void run() { if (!a.isDestroyed() && a.web != null) a.web.evaluateJavascript("window.onUpdate&&onUpdate()", null); } });
            } catch (IOException | RuntimeException e) { looked = 0; } // not online: the next visit asks again
        } }).start();
    }
    /** The wallpaper leaves its figures just after this page has covered it. */
    @Override public void onSharedPreferenceChanged(SharedPreferences p, String key) { if (!isDestroyed() && web != null && Settings.RAN.equals(key)) web.evaluateJavascript("window.onRan&&onRan()", null); }

    final class Bridge {
        @JavascriptInterface public String load() { return Settings.load(ConfigActivity.this); }
        @JavascriptInterface public void save(String json) { save(json, 0); }
        @JavascriptInterface public void save(String json, int clear) { Settings.save(ConfigActivity.this, json, clear); }
        /** The fastest this screen goes, and how the wallpaper ran the last time it was on screen (null before that). */
        @JavascriptInterface public String status() {
            Display d = getWindowManager().getDefaultDisplay(); float hz = d.getRefreshRate(); for (Display.Mode m : d.getSupportedModes()) hz = Math.max(hz, m.getRefreshRate());
            return "{\"hz\":" + Math.round(hz) + ",\"ran\":" + getSharedPreferences(Settings.FILE, 0).getString(Settings.RAN, "null") + "}";
        }
        /** The version number of a newer Vigil, or nothing. */
        @JavascriptInterface public String update() { Update u = update; return u == null ? "" : u.version; }
        /** Its download, or what is new in it, in the browser. Android asks before it installs anything. */
        @JavascriptInterface public void open(final boolean download) { runOnUiThread(new Runnable() { public void run() {
            Update u = update; if (u == null) return;
            try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(download ? u.file : u.page))); }
            catch (ActivityNotFoundException e) { Toast.makeText(ConfigActivity.this, "Vigil needs a web browser for this", Toast.LENGTH_LONG).show(); }
        } }); }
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
