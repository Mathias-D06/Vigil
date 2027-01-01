package android.os;
public class PowerManager { public static final String ACTION_POWER_SAVE_MODE_CHANGED = "saver"; public static boolean saving; public boolean isPowerSaveMode() { return saving; } }
