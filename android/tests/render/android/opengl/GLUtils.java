package android.opengl;
import android.graphics.Bitmap; import java.nio.*;
public class GLUtils { public static void texImage2D(int target, int level, Bitmap b, int border) {
    int w = b.getWidth(), h = b.getHeight(); ByteBuffer d = ByteBuffer.allocateDirect(w * h * 4); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int c = b.im.getRGB(x, y); d.put((byte) (c >> 16)).put((byte) (c >> 8)).put((byte) c).put((byte) (c >> 24)); } d.position(0);
    GLES30.glTexImage2D(target, level, GLES30.GL_RGBA, w, h, border, GLES30.GL_RGBA, GLES30.GL_UNSIGNED_BYTE, d); } }
