package android.graphics;
import java.awt.font.*;
public class Paint {
    public static final int ANTI_ALIAS_FLAG = 1; public enum Align { CENTER }
    static final FontRenderContext FRC = new FontRenderContext(null, true, true); java.awt.Font f = new java.awt.Font("DejaVu Sans Mono", 1, 10); int color;
    public Paint(int flags) { } public void setColor(int c) { color = c; } public void setTypeface(Typeface t) { } public void setTextAlign(Align a) { } public void setTextSize(float s) { f = f.deriveFont(s); }
    public float measureText(String s) { return (float) f.getStringBounds(s, FRC).getWidth(); }
    public float ascent() { return -f.getLineMetrics("X", FRC).getAscent(); } public float descent() { return f.getLineMetrics("X", FRC).getDescent(); }
}
