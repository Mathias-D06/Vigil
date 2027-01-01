package android.hardware;
public class SensorManager {
    public static final int AXIS_X = 1, AXIS_Y = 2, AXIS_MINUS_X = 129, AXIS_MINUS_Y = 130, SENSOR_DELAY_GAME = 1; public static boolean on;
    public Sensor getDefaultSensor(int t) { return new Sensor(); } public boolean registerListener(SensorEventListener l, Sensor s, int d, android.os.Handler h) { return on = true; } public void unregisterListener(SensorEventListener l) { on = false; }
    public static void getRotationMatrixFromVector(float[] r, float[] v) { } public static boolean remapCoordinateSystem(float[] a, int x, int y, float[] b) { return true; }
}
