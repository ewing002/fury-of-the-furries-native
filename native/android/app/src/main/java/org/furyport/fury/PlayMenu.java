package org.furyport.fury;

import android.view.*;
import java.io.File;
import org.portui.*;

/** The drop-down menu during the game: filter, effect, FPS, volume, touch buttons. The game stands still behind it and shows every
 *  change at once. It saves the settings itself (video.hpp applySetting), so nothing is written here. */
class PlayMenu extends Ui.Panel {
    private final FuryActivity game;
    private boolean edit;

    static PlayMenu open(FuryActivity a) {
        Ini ini = new Ini(new File(a.getFilesDir(), "fury.ini"));
        Lang.load(a, ini.str("language", ""));
        java.util.Map<String, Integer> now = new java.util.HashMap<>();
        Ui ui = new Ui(a, new Ui.Store() {
            @Override public int get(String k, int d) { Integer v = now.get(k); return v == null ? ini.get(k, d) : v; }
            @Override public String str(String k, String d) { return ini.str(k, d); }
            @Override public void set(String k, String v) { now.put(k, Integer.parseInt(v)); FuryActivity.nativeSetting(k, Integer.parseInt(v)); }
        }, 0xFFFF9628);
        return new PlayMenu(a, ui);
    }

    private PlayMenu(FuryActivity a, Ui ui) {
        super(ui, null);
        game = a;
        LauncherActivity.pictureSettings(ui, body, false);
        ui.slider(body, "Volume", null, "volume", 100, 0, 100, 5, "%", null);
        LauncherActivity.touchSettings(ui, body, false);
        ui.button(body, "Move and resize the buttons", () -> { edit = true; dismiss(); });
        ui.button(body, "Back to the game", this::dismiss);
        ui.button(body, "Quit to the launcher", () -> { dismiss(); a.finish(); });
        place(Gravity.TOP | Gravity.END, ui.dp(390), 0, ui.dp(8));
        setOnDismissListener(d -> { FuryActivity.nativeSetting(edit ? "edit" : "menu", edit ? 1 : 0); game.menuClosed(); });
    }

    @Override public void show() {
        super.show();
        scroll.setTranslationY(-scroll.getResources().getDisplayMetrics().heightPixels * 0.4f);      // drops down from the button
        scroll.setAlpha(0);
        scroll.animate().translationY(0).alpha(1).setDuration(160).start();
    }
}
