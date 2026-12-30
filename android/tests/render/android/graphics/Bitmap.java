package android.graphics;
import java.awt.image.BufferedImage;
public class Bitmap {
    public enum Config { ARGB_8888 } public final BufferedImage im; Bitmap(int w, int h) { im = new BufferedImage(w, h, BufferedImage.TYPE_INT_ARGB); }
    public static Bitmap createBitmap(int w, int h, Config c) { return new Bitmap(w, h); }
    public static Bitmap createBitmap(Bitmap b, int x, int y, int w, int h, Matrix m, boolean filter) { if (m.x != 1 || m.y != -1) throw new RuntimeException("only a flip"); Bitmap o = new Bitmap(w, h); for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) o.im.setRGB(i, h - 1 - j, b.im.getRGB(x + i, y + j)); return o; }
    public void eraseColor(int c) { for (int y = 0; y < getHeight(); y++) for (int x = 0; x < getWidth(); x++) im.setRGB(x, y, c); }
    public int getWidth() { return im.getWidth(); } public int getHeight() { return im.getHeight(); } public void recycle() { }
    public void getPixels(int[] o, int off, int stride, int x, int y, int w, int h) { im.getRGB(x, y, w, h, o, off, stride); }
}
