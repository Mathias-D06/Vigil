package android.graphics;
import java.awt.*; import java.awt.geom.*;
public class Canvas {
    final Graphics2D g; private Shape kept;
    public Canvas(Bitmap b) { g = b.im.createGraphics(); g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON); g.setRenderingHint(RenderingHints.KEY_TEXT_ANTIALIASING, RenderingHints.VALUE_TEXT_ANTIALIAS_ON); g.setRenderingHint(RenderingHints.KEY_FRACTIONALMETRICS, RenderingHints.VALUE_FRACTIONALMETRICS_ON); g.setColor(java.awt.Color.WHITE); }
    public int save() { kept = g.getClip(); return 1; } public void restore() { g.setClip(kept); } public boolean clipRect(float l, float t, float r, float b) { g.clip(new Rectangle2D.Float(l, t, r - l, b - t)); return true; }
    public void drawCircle(float x, float y, float r, Paint p) { g.fill(new Ellipse2D.Float(x - r, y - r, r * 2, r * 2)); } public void drawRect(float l, float t, float r, float b, Paint p) { g.fill(new Rectangle2D.Float(l, t, r - l, b - t)); }
    public void drawPath(Path a, Paint p) { g.fill(a.p); } public void drawText(String s, float x, float y, Paint p) { g.setFont(p.f); g.drawString(s, x - p.measureText(s) / 2, y); }
}
