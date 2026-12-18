package org.furyport.fury;

import android.content.Intent;
import android.widget.LinearLayout;
import java.io.*;
import java.util.List;
import java.util.Locale;
import org.portui.*;

/** Fury of the Furries' launcher: what the PC launcher (src/launcher.c) has, as far as it makes sense on a phone. Everything goes to
 *  files/fury.ini, which the game reads when it starts. */
public class LauncherActivity extends PortLauncher {
    private static final int[] TARGET = {35, 60, 90, 120, 144};
    private static final String[] FILTER = {"Nearest", "Bilinear", "Sharp bilinear", "Bicubic"}, EFFECT = {"None", "Scanlines", "CRT", "CRT curved"};
    private static final String[] NEED = {"DAT/DATA01.BIN", "DAT/MESSAGES.ENG", "DEC/DECOR01.LBM", "KMD/INTRO2.KMD", "PIC/FONT.LBM", "PIC/TINIES.LBM", "SND/SAMPLE01.IFF", "SPR/SPR00.LBM"};
    private String bench = "", benchBefore;
    private boolean tuning;

    @Override protected String title() { return "OpenFury"; }
    @Override protected String subtitle() { return "Fury of the Furries (DOS, 1993) - native Android port"; }
    @Override protected int accent() { return 0xFFFF9628; }
    @Override protected String iniName() { return "fury.ini"; }
    @Override protected String importLabel() { return "Import from a .zip"; }
    @Override protected Intent game(String... args) { return new Intent(this, FuryActivity.class).putExtra("args", args); }
    @Override protected String status() {
        if (!ready()) return Ui.t("The game's files are missing: import them from your own copy of the game");
        return Ui.t("Ready to play") + (bench.isEmpty() ? "" : "\n\n" + Ui.t("Last benchmark") + ":\n" + bench);
    }

    @Override protected void settings() {
        bench = lastBench();
        LinearLayout d = page("Display");
        pictureSettings(ui, d, true);
        ui.choice(d, "Aspect ratio", "4:3 is the original. The wide playfields show more of the level, without stretching; the menus stay 4:3.", "aspect", 0,
            new String[]{"4:3 (the original monitor)", "8:5 (square pixels)", "Whole-number scale", "Fill the screen", "16:9 wide playfield", "21:9 wide playfield"}, new int[]{0, 1, 2, 3, 4, 5}, null);

        LinearLayout s = page("Sound");
        ui.toggle(s, "Sound", null, "sound", 1, null);
        ui.slider(s, "Volume", null, "volume", 100, 0, 100, 5, "%", () -> ui.get("sound", 1) != 0);
        ui.slider(s, "Music", "The AdLib music, against the sound effects.", "music", 100, 0, 100, 5, "%", () -> ui.get("sound", 1) != 0);
        ui.note(s, "The game's own menu can switch the music style and the sound effects too.");

        LinearLayout t = page("Touch controls");
        touchSettings(ui, t, true);
        ui.button(t, "Move and resize the buttons", () -> start("--touch-edit"));

        LinearLayout c = page("Controller");
        android.widget.TextView who = ui.note(c, "");
        ui.watch(() -> { String n = Ui.controllerName(); who.setText(n.isEmpty() ? Ui.t("No controller found (it can be connected at any time)") : Ui.t("Connected") + ": " + n); });
        ui.padButton(c, "Jump", "pad_jump", "a");
        ui.padButton(c, "Fire / use", "pad_fire", "x,righttrigger");
        ui.padButton(c, "Menu (Esc)", "pad_start", "start");
        ui.padButton(c, "Back", "pad_back", "b");
        ui.padButton(c, "Settings menu", "pad_menu", "rightstick");
        ui.note(c, "Tap, then press the button. Hold your finger on it: one more button for the same action.");
        ui.note(c, "Walk: the d-pad or the left stick. Down: change furry.");
        ui.slider(c, "Dead zone", "The part around the middle where the stick does nothing.", "deadzone", 25, 10, 90, 5, "%", null);

        LinearLayout g = page("Game");
        ui.toggle(g, "The original intro", "The Kalisto intro with its films (INTRO.DAT) before the menu. Any key skips it.", "intro", 1, null);
        ui.toggle(g, "Level select", "L (or Y) in the main menu: any level of the map. An addition.", "levelselect", 1, null);
        autostartSettings(g);
        String[] fps = new String[TARGET.length];
        for (int i = 0; i < fps.length; i++) fps[i] = TARGET[i] + " FPS";
        ui.list(g, "Target FPS", "What the button below aims at. The game itself runs at 35 frames per second; more is headroom.", fps,
            () -> { for (int i = 0; i < TARGET.length; i++) if (TARGET[i] == ui.get("targetfps", 60)) return i; return 1; }, i -> ui.set("targetfps", TARGET[i]));
        ui.button(g, "Tune the settings to it", () -> { tuning = true; new File(getFilesDir(), "tune.txt").delete(); start("--tune", "" + ui.get("targetfps", 60)); });
        commonButtons(g);
        ui.button(g, "Run benchmark", () -> { benchBefore = lastBench() + size(); start("--benchmark"); });
        resetButton(g);

        languageSettings(page("Language"));

        LinearLayout f = page("Game files");
        android.widget.TextView have = ui.note(f, "");
        ui.watch(() -> have.setText(Ui.t(ready() ? "The game's files are here, it can be played." : "The game's files are not here yet. Choose your own copy of Fury of the Furries (the folder of the DOS game, or a .zip of it).")));
        ui.note(f, "The folder of the DOS game (with DAT, DEC, KMD, PIC, SND, SPR in it). Nothing of the game is included; your files are only read.");
        importSettings(f);
    }

    /** Shared with the menu in the game (PlayMenu). */
    static void pictureSettings(Ui ui, LinearLayout d, boolean hints) {
        ui.choice(d, "Scaling filter", hints ? "Nearest is the original look." : null, "filter", 0, new String[]{"Nearest", "Sharp bilinear", "Bilinear", "Bicubic"}, new int[]{0, 2, 1, 3}, null);
        ui.choice(d, "Screen effect", null, "effect", 0, new String[]{"None", "Scanlines", "CRT", "CRT curved"}, new int[]{0, 1, 2, 3}, null);
        ui.slider(d, "Effect strength", hints ? "How dark it is between the picture lines." : null, "scanlines", 60, 0, 100, 5, "%", () -> ui.get("effect", 0) > 0);
        ui.slider(d, "Curvature", hints ? "How much the curved CRT screen bends." : null, "curve", 50, 0, 100, 5, "%", () -> ui.get("effect", 0) == 3);
        ui.toggle(d, "Show FPS", hints ? "Frames per second in the corner. The game itself runs at 35." : null, "fps", 0, null);
        if (hints) ui.note(d, "All of this can be changed during the game too: the small button at the top right.");
    }

    static void touchSettings(Ui ui, LinearLayout t, boolean hints) {
        ui.choice(t, "Touch buttons", hints ? "Automatic: they disappear while a controller is used. Off: a tap shows only the menu button, for a moment." : null,
            "touchshow", 1, new String[]{"Off", "Automatic", "Always"}, new int[]{0, 1, 2}, null);
        ui.slider(t, "Visibility of the buttons", null, "touchalpha", 100, 20, 100, 5, "%", () -> ui.get("touchshow", 1) != 0);
    }

    @Override protected void original() {
        String[] k = {"filter", "effect", "aspect", "fps", "levelselect", "intro"};
        int[] v = {0, 0, 0, 0, 0, 1};
        for (int i = 0; i < k.length; i++) ui.set(k[i], v[i]);
    }
    @Override protected void reset() {
        ini.reset("language");
    }

    // ---- the game's files: in the APK (assets/fury, copied by main.cpp), in Android/data/<package>/files, or imported here into files/game
    private File gameDir() { return new File(getFilesDir(), "game"); }
    private boolean inApk() { try (InputStream i = getAssets().open("fury/files.txt")) { return true; } catch (IOException e) { return false; } }
    private static boolean has(File d) { return d != null && new File(d, "DAT/DATA01.BIN").isFile(); }
    @Override protected boolean ready() { return has(gameDir()) || has(getExternalFilesDir(null)) || inApk(); }

    /** the folder of a file of the DOS game, by its name ("" = the game's own folder); null = not one of the game's files (the same as launcher.c) */
    static String folder(String n) {
        int dot = n.lastIndexOf('.');
        if (dot < 0) return null;
        String ext = n.substring(dot);
        if (n.equals("INTRO.DAT")) return "";
        if (ext.equals(".KMD")) return "KMD";
        if (ext.equals(".IFF")) return "SND";
        if (ext.equals(".LBM")) return n.startsWith("DECOR") ? "DEC" : n.startsWith("SPR") && !n.startsWith("SPRITE") ? "SPR" : "PIC";
        if (n.startsWith("MESSAGES.")) return "DAT";
        if (ext.equals(".BIN") && !n.equals("GAMEDAT.BIN") && (n.startsWith("DATA") || n.startsWith("DEMO") || n.equals("CDATA.BIN") || n.equals("FDATA.BIN") || n.equals("SDATA.BIN"))) return "DAT";
        return null;
    }
    @Override protected boolean wanted(String n) { return folder(n.toUpperCase(Locale.ROOT)) != null; }
    @Override protected String importFiles(List<File> l) {
        int done = 0;
        for (File f : l) {
            String n = f.getName();
            n = n.substring(n.indexOf('_') + 1).toUpperCase(Locale.ROOT);           // PortLauncher keeps them as "<number>_<name>"
            String sub = folder(n);
            if (sub == null) continue;
            File to = new File(sub.isEmpty() ? gameDir() : new File(gameDir(), sub), n);
            to.getParentFile().mkdirs();
            try (InputStream i = new FileInputStream(f)) {
                if (!Files.write(to, Files.all(i))) return Ui.t("The files could not be written.");
            } catch (IOException e) { return Ui.t("The files could not be written.") + " " + e.getMessage(); }
            done++;
        }
        if (done == 0) return Ui.t("No Fury of the Furries files were found in what you chose.");
        for (String need : NEED) if (!new File(gameDir(), need).isFile()) return Ui.t("Not all of the game's files are there (DAT, DEC, KMD, PIC, SND and SPR are needed).") + "\n(" + need + ")";
        return "";
    }

    private String lastBench() { String[] l = Files.read(new File(getFilesDir(), "benchmark.txt")).trim().split("\n"); return l[l.length - 1].trim(); }
    private long size() { return new File(getFilesDir(), "benchmark.txt").length(); }
    @Override protected void back() {
        if (tuning) {
            tuning = false;
            String[] r = Files.read(new File(getFilesDir(), "tune.txt")).trim().split(" ");
            ui.ask("Tune the settings to it", r.length < 5 ? "The benchmark was stopped before its end."
                : Ui.t(r[0].equals("1") ? "Set" : "The target cannot be reached; the fastest is set") + ": " + Ui.t(FILTER[Integer.parseInt(r[2])]) + ", " + Ui.t(EFFECT[Integer.parseInt(r[3])]) + " (" + r[4] + " FPS)", null, null);
            return;
        }
        if (benchBefore == null) return;
        boolean done = !benchBefore.equals(lastBench() + size());
        benchBefore = null;
        ui.ask("Run benchmark", done ? lastBench() : "The benchmark was stopped before its end.", null, null);
    }
}
