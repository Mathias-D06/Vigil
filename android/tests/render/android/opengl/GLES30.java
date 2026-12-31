package android.opengl;
import java.lang.foreign.*; import java.lang.invoke.*; import java.nio.*; import java.util.*;
import static java.lang.foreign.ValueLayout.*;
/** The part of Android's GLES30 that Painter uses, calling the computer's own OpenGL ES 3 driver. Uniform names that a shader doesn't have are kept in MISSING. */
public class GLES30 {
    public static final int GL_VERTEX_SHADER = 0x8B31, GL_FRAGMENT_SHADER = 0x8B30, GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82, GL_ACTIVE_UNIFORMS = 0x8B86, GL_TEXTURE_2D = 0xDE1, GL_TEXTURE0 = 0x84C0, GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_MAG_FILTER = 0x2800,
        GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803, GL_CLAMP_TO_EDGE = 0x812F, GL_NEAREST = 0x2600, GL_LINEAR = 0x2601, GL_RGBA8 = 0x8058, GL_RGBA16F = 0x881A, GL_RGBA = 0x1908, GL_HALF_FLOAT = 0x140B, GL_UNSIGNED_BYTE = 0x1401,
        GL_FRAMEBUFFER = 0x8D40, GL_COLOR_ATTACHMENT0 = 0x8CE0, GL_COLOR_BUFFER_BIT = 0x4000, GL_TRIANGLES = 4, GL_EXTENSIONS = 0x1F03, GL_FRAMEBUFFER_COMPLETE = 0x8CD5,
        GL_RGB10_A2 = 0x8059, GL_UNSIGNED_INT_2_10_10_10_REV = 0x8368;
    static final Linker L = Linker.nativeLinker(); static final Arena A = Arena.global(); static final SymbolLookup EGL = SymbolLookup.libraryLookup("libEGL.so.1", A); static final Map<String, MethodHandle> H = new HashMap<>();
    static MethodHandle egl(String n, FunctionDescriptor d) { return L.downcallHandle(EGL.find(n).get(), d); }
    static MemorySegment str(String s) { return A.allocateFrom(s); }
    static Object call(String name, MemoryLayout ret, Object... a) { try {
        MethodHandle h = H.get(name);
        if (h == null) { MemoryLayout[] l = new MemoryLayout[a.length]; for (int i = 0; i < l.length; i++) l[i] = a[i] instanceof Integer ? JAVA_INT : a[i] instanceof Float ? JAVA_FLOAT : ADDRESS;
            MemorySegment f = (MemorySegment) egl("eglGetProcAddress", FunctionDescriptor.of(ADDRESS, ADDRESS)).invoke(str(name)); if (f.address() == 0) throw new RuntimeException("no " + name); H.put(name, h = L.downcallHandle(f, ret == null ? FunctionDescriptor.ofVoid(l) : FunctionDescriptor.of(ret, l))); }
        return h.invokeWithArguments(a); } catch (Throwable t) { throw new RuntimeException(name, t); } }
    static int num(String n, Object... a) { return (Integer) call(n, JAVA_INT, a); }
    static void out(int n, int[] to, int at, java.util.function.Consumer<MemorySegment> f) { try (Arena t = Arena.ofConfined()) { MemorySegment m = t.allocate(JAVA_INT, n); f.accept(m); for (int i = 0; i < n; i++) to[at + i] = m.getAtIndex(JAVA_INT, i); } }

    /** Opens an off-screen window of this size. */
    public static void window(int w, int h) { try {
        MemorySegment d = (MemorySegment) egl("eglGetPlatformDisplay", FunctionDescriptor.of(ADDRESS, JAVA_INT, ADDRESS, ADDRESS)).invoke(0x31DD, MemorySegment.NULL, MemorySegment.NULL), c = A.allocate(ADDRESS), n = A.allocate(JAVA_INT);
        int ok = (int) egl("eglInitialize", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS)).invoke(d, MemorySegment.NULL, MemorySegment.NULL); egl("eglBindAPI", FunctionDescriptor.of(JAVA_INT, JAVA_INT)).invoke(0x30A0);
        ok &= (int) egl("eglChooseConfig", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, JAVA_INT, ADDRESS)).invoke(d, A.allocateFrom(JAVA_INT, 0x3033, 1, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3040, 0x40, 0x3038), c, 1, n); MemorySegment cfg = c.get(ADDRESS, 0);
        MemorySegment x = (MemorySegment) egl("eglCreateContext", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invoke(d, cfg, MemorySegment.NULL, A.allocateFrom(JAVA_INT, 0x3098, 3, 0x3038));
        MemorySegment s = (MemorySegment) egl("eglCreatePbufferSurface", FunctionDescriptor.of(ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invoke(d, cfg, A.allocateFrom(JAVA_INT, 0x3057, w, 0x3056, h, 0x3038));
        ok &= (int) egl("eglMakeCurrent", FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS, ADDRESS)).invoke(d, s, s, x); if (ok == 0) throw new RuntimeException("no OpenGL ES 3 here"); } catch (Throwable t) { throw new RuntimeException(t); } }
    public static String glGetString(int n) { return ((MemorySegment) call("glGetString", ADDRESS, n)).reinterpret(Long.MAX_VALUE).getString(0); } public static int glGetError() { return num("glGetError"); }
    public static java.awt.image.BufferedImage picture(int w, int h) { MemorySegment m = A.allocate(w * h * 4L); call("glReadPixels", null, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, m); java.awt.image.BufferedImage b = new java.awt.image.BufferedImage(w, h, 1);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { long i = ((long) (h - 1 - y) * w + x) * 4; b.setRGB(x, y, (m.get(JAVA_BYTE, i) & 255) << 16 | (m.get(JAVA_BYTE, i + 1) & 255) << 8 | m.get(JAVA_BYTE, i + 2) & 255); } return b; }
    /** Which uniforms of a shader were never given a value. */
    public static final Map<Integer, Set<String>> SET = new TreeMap<>();
    public static Set<String> unset(int p) { int[] n = new int[1]; glGetProgramiv(p, GL_ACTIVE_UNIFORMS, n, 0); Set<String> o = new TreeSet<>(); MemorySegment b = A.allocate(256), t = A.allocate(16);
        for (int i = 0; i < n[0]; i++) { call("glGetActiveUniform", null, p, i, 256, t, t.asSlice(4), t.asSlice(8), b); o.add(b.getString(0).replace("[0]", "")); } o.removeAll(SET.getOrDefault(p, Set.of())); return o; }

    public static int glCreateProgram() { return num("glCreateProgram"); } public static int glCreateShader(int t) { return num("glCreateShader", t); }
    public static void glShaderSource(int s, String src) { MemorySegment p = A.allocate(ADDRESS); p.set(ADDRESS, 0, str(src)); call("glShaderSource", null, s, 1, p, MemorySegment.NULL); } public static void glCompileShader(int s) { call("glCompileShader", null, s); }
    public static void glGetShaderiv(int s, int p, int[] o, int at) { out(1, o, at, m -> call("glGetShaderiv", null, s, p, m)); } public static void glGetProgramiv(int s, int p, int[] o, int at) { out(1, o, at, m -> call("glGetProgramiv", null, s, p, m)); }
    static String log(String f, int s) { MemorySegment m = A.allocate(8192); call(f, null, s, 8192, MemorySegment.NULL, m); return m.getString(0); } public static String glGetShaderInfoLog(int s) { return log("glGetShaderInfoLog", s); } public static String glGetProgramInfoLog(int s) { return log("glGetProgramInfoLog", s); }
    public static void glDeleteShader(int s) { call("glDeleteShader", null, s); } public static void glDeleteProgram(int p) { SET.remove(p); call("glDeleteProgram", null, p); }
    public static void glAttachShader(int p, int s) { call("glAttachShader", null, p, s); } public static void glLinkProgram(int p) { call("glLinkProgram", null, p); } public static void glUseProgram(int p) { call("glUseProgram", null, p); }
    public static int glGetUniformLocation(int p, String n) { SET.computeIfAbsent(p, k -> new TreeSet<>()).add(n); return num("glGetUniformLocation", p, str(n)); }
    public static void glGenTextures(int n, int[] o, int at) { out(n, o, at, m -> call("glGenTextures", null, n, m)); } public static void glGenFramebuffers(int n, int[] o, int at) { out(n, o, at, m -> call("glGenFramebuffers", null, n, m)); } public static void glGenVertexArrays(int n, int[] o, int at) { out(n, o, at, m -> call("glGenVertexArrays", null, n, m)); }
    public static void glBindVertexArray(int a) { call("glBindVertexArray", null, a); } public static void glBindTexture(int t, int a) { call("glBindTexture", null, t, a); } public static void glActiveTexture(int a) { call("glActiveTexture", null, a); } public static void glTexParameteri(int t, int p, int v) { call("glTexParameteri", null, t, p, v); }
    public static void glTexImage2D(int t, int l, int f, int w, int h, int b, int e, int y, Buffer d) { call("glTexImage2D", null, t, l, f, w, h, b, e, y, d == null ? MemorySegment.NULL : MemorySegment.ofBuffer(d)); }
    public static void glBindFramebuffer(int t, int f) { call("glBindFramebuffer", null, t, f); } public static void glFramebufferTexture2D(int t, int a, int x, int i, int l) { call("glFramebufferTexture2D", null, t, a, x, i, l); } public static int glCheckFramebufferStatus(int t) { return num("glCheckFramebufferStatus", t); }
    public static void glInvalidateFramebuffer(int t, int n, int[] a, int at) { try (Arena m = Arena.ofConfined()) { MemorySegment s = m.allocate(JAVA_INT, n); for (int i = 0; i < n; i++) s.setAtIndex(JAVA_INT, i, a[at + i]); call("glInvalidateFramebuffer", null, t, n, s); } }
    public static void glClearColor(float r, float g, float b, float a) { call("glClearColor", null, r, g, b, a); } public static void glClear(int m) { call("glClear", null, m); } public static void glViewport(int x, int y, int w, int h) { call("glViewport", null, x, y, w, h); } public static void glDrawArrays(int m, int f, int n) { call("glDrawArrays", null, m, f, n); }
    public static void glUniform1f(int l, float a) { call("glUniform1f", null, l, a); } public static void glUniform2f(int l, float a, float b) { call("glUniform2f", null, l, a, b); } public static void glUniform3f(int l, float a, float b, float c) { call("glUniform3f", null, l, a, b, c); } public static void glUniform4f(int l, float a, float b, float c, float d) { call("glUniform4f", null, l, a, b, c, d); }
    public static void glUniform1i(int l, int a) { call("glUniform1i", null, l, a); } public static void glUniform4i(int l, int a, int b, int c, int d) { call("glUniform4i", null, l, a, b, c, d); } public static void glUniform4fv(int l, int n, float[] v, int at) { try (Arena t = Arena.ofConfined()) { call("glUniform4fv", null, l, n, t.allocateFrom(JAVA_FLOAT, v)); } }
}
