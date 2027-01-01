package android.os;
public class Handler { public Handler(Looper l) { } public boolean post(Runnable r) { r.run(); return true; } public void removeCallbacks(Runnable r) { } } // everything happens at once, on one thread
