package app.vigil.eye;
/** Draws nothing and counts. */
final class Painter {
    static int drawn; static float open; int W = 1080, H = 2400; boolean ok = true; Painter(String a, String b, String c, String d) { } void layout(Settings S, int w, int h) { } float size(Settings S) { return 400; } float posY(Settings S) { return 0; } float[] toEye(Settings S, float x, float y) { return new float[]{x, y}; }
    void draw(Eye e) { drawn++; open = e.eyeOn ? e.open : 1; }
}
