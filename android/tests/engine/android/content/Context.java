package android.content;
public abstract class Context {
    public static final String POWER_SERVICE = "power", SENSOR_SERVICE = "sensor", DISPLAY_SERVICE = "display";
    public static final Prefs prefs = new Prefs(); public static BroadcastReceiver receiver;
    public SharedPreferences getSharedPreferences(String n, int m) { return prefs; }
    public Object getSystemService(String n) { return n.equals("power") ? new android.os.PowerManager() : n.equals("sensor") ? new android.hardware.SensorManager() : null; }
    public Intent registerReceiver(BroadcastReceiver r, IntentFilter f, String p, android.os.Handler h) { receiver = r; return null; } public void unregisterReceiver(BroadcastReceiver r) { if (receiver != r) throw new RuntimeException("not registered"); receiver = null; }
    public android.content.res.AssetManager getAssets() { return new android.content.res.AssetManager(); } public android.content.res.Resources getResources() { return null; }
}
