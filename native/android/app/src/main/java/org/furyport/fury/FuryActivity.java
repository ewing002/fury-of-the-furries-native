package org.furyport.fury;

import android.os.Bundle;
import android.view.WindowManager;
import org.libsdl.app.SDLActivity;
import org.portui.Ui;

/** The game: SDL2 runs the native port (libmain.so: src/main.cpp main()) in its own thread. It is started by LauncherActivity and has a
 *  process of its own, so that every start is a clean one. */
public class FuryActivity extends SDLActivity {
    private PlayMenu menu;

    static native void nativeSetting(String key, int value);      // src/android.c -> video.hpp applySetting()

    @Override protected String[] getLibraries() { return new String[]{"SDL2", "main"}; }
    @Override protected String[] getArguments() { String[] a = getIntent().getStringArrayExtra("args"); return a == null ? new String[0] : a; }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        Ui.hideBars(getWindow());
    }

    @Override public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) Ui.hideBars(getWindow());
    }

    /** Called from the game's thread (android.c): the small button at the top right, or the controller's menu button. */
    public void openMenu() {
        runOnUiThread(() -> {
            if (isFinishing() || menu != null) return;
            nativeSetting("menu", 1);
            menu = PlayMenu.open(this);
            menu.show();
        });
    }
    /** Text for the game's picture (FPS, messages, button labels) in the system's typeface, Roboto: {width, height, ARGB pixels ...}. Called from the game's thread. */
    public int[] renderText(String s, int size) {
        android.graphics.Paint p = new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG | android.graphics.Paint.SUBPIXEL_TEXT_FLAG);
        p.setTypeface(android.graphics.Typeface.create("sans-serif", android.graphics.Typeface.NORMAL));
        p.setTextSize(size);
        p.setColor(0xFFFFFFFF);
        android.graphics.Paint.FontMetrics m = p.getFontMetrics();
        int w = (int) Math.ceil(p.measureText(s)) + 4, h = (int) Math.ceil(m.descent - m.ascent) + 4;
        android.graphics.Bitmap b = android.graphics.Bitmap.createBitmap(w, h, android.graphics.Bitmap.Config.ARGB_8888);
        new android.graphics.Canvas(b).drawText(s, 2, 2 - m.ascent, p);
        int[] r = new int[2 + w * h];
        r[0] = w; r[1] = h;
        b.getPixels(r, 2, w, 0, 0, w, h);
        b.recycle();
        return r;
    }

    void menuClosed() { menu = null; }

    @Override protected void onDestroy() {
        if (menu != null) menu.dismiss();
        super.onDestroy();
        System.exit(0);
    }
}
