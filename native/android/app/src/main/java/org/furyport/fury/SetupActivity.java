package org.furyport.fury;

import android.app.Activity;
import android.content.ContentResolver;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Color;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Locale;

/*
 * Start screen. The original game files are not part of the public APK, so on first start the user picks the
 * folder that holds them (system folder picker, no storage permission needed); they are copied into the app's
 * internal storage (files/game). The native side (src/main.cpp) looks for game data in this order:
 * Android/data/org.furyport.fury/files, then files/game (copied here, or unpacked from assets/fury in a
 * private build that bundles the data).
 */
public class SetupActivity extends Activity {
    private static final int PICK = 1;
    private static final List<String> DIRS = Arrays.asList("DAT", "DEC", "KMD", "PIC", "SND", "SPR");
    private TextView status;
    private Button pick;

    static boolean hasData(File dir) { return dir != null && new File(dir, "DAT/DATA01.BIN").isFile(); }

    private boolean dataReady() {
        if (hasData(getExternalFilesDir(null)) || hasData(new File(getFilesDir(), "game"))) return true;
        try { InputStream in = getAssets().open("fury/files.txt"); in.close(); return true; } catch (Exception e) { return false; }
    }

    private void startGame() {
        startActivity(new Intent(this, FuryActivity.class));
        finish();
    }

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        if (dataReady()) { startGame(); return; }
        LinearLayout l = new LinearLayout(this);
        l.setOrientation(LinearLayout.VERTICAL);
        l.setGravity(Gravity.CENTER);
        l.setBackgroundColor(Color.BLACK);
        int pad = (int) (24 * getResources().getDisplayMetrics().density);
        l.setPadding(pad, pad, pad, pad);
        TextView t = new TextView(this);
        t.setTextColor(Color.WHITE);
        t.setTextSize(18);
        t.setGravity(Gravity.CENTER);
        t.setText("Fury of the Furries\n\nThe original game files are needed (DAT, DEC, KMD, PIC, SND, SPR folders and INTRO.DAT).\n"
                + "Copy them to the phone (for example to Download/Fury), then select that folder.");
        l.addView(t);
        pick = new Button(this);
        pick.setText("Select game folder");
        pick.setOnClickListener(v -> openPicker());
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        lp.topMargin = pad;
        l.addView(pick, lp);
        status = new TextView(this);
        status.setTextColor(Color.LTGRAY);
        status.setGravity(Gravity.CENTER);
        l.addView(status, lp);
        setContentView(l);
    }

    private void openPicker() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        try { startActivityForResult(i, PICK); } catch (Exception e) { status.setText("No folder picker available on this device."); }
    }

    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        super.onActivityResult(req, res, data);
        if (req != PICK || res != RESULT_OK || data == null || data.getData() == null) return;
        final Uri tree = data.getData();
        pick.setEnabled(false);
        status.setText("Copying...");
        new Thread(() -> {
            String err = importTree(tree);
            runOnUiThread(() -> {
                if (err == null) { startGame(); return; }
                status.setText(err);
                pick.setEnabled(true);
            });
        }).start();
    }

    // one child of a document tree: id, upper-case name, folder or not
    private static class Doc { String id, name; boolean dir; }

    private List<Doc> children(Uri tree, String id) {
        List<Doc> out = new ArrayList<>();
        Uri u = DocumentsContract.buildChildDocumentsUriUsingTree(tree, id);
        String[] cols = { DocumentsContract.Document.COLUMN_DOCUMENT_ID, DocumentsContract.Document.COLUMN_DISPLAY_NAME, DocumentsContract.Document.COLUMN_MIME_TYPE };
        try (Cursor c = getContentResolver().query(u, cols, null, null, null)) {
            while (c != null && c.moveToNext()) {
                Doc d = new Doc();
                d.id = c.getString(0);
                d.name = c.getString(1) == null ? "" : c.getString(1).toUpperCase(Locale.ROOT);
                d.dir = DocumentsContract.Document.MIME_TYPE_DIR.equals(c.getString(2));
                out.add(d);
            }
        } catch (Exception e) { /* empty */ }
        return out;
    }

    // the folder that holds DAT: the picked one, or one of its subfolders (two levels deep)
    private String findGameDir(Uri tree, String id, int depth) {
        List<Doc> ch = children(tree, id);
        for (Doc d : ch) if (d.dir && d.name.equals("DAT")) return id;
        if (depth > 0) for (Doc d : ch) if (d.dir) { String r = findGameDir(tree, d.id, depth - 1); if (r != null) return r; }
        return null;
    }

    private void copy(Uri tree, String id, File dst) throws Exception {
        ContentResolver cr = getContentResolver();
        try (InputStream in = cr.openInputStream(DocumentsContract.buildDocumentUriUsingTree(tree, id)); OutputStream out = new FileOutputStream(dst)) {
            byte[] buf = new byte[65536];
            int n;
            while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
        }
    }

    private String importTree(Uri tree) {
        try {
            String root = findGameDir(tree, DocumentsContract.getTreeDocumentId(tree), 2);
            if (root == null) return "No DAT folder found in the selected folder. Select the folder that contains DAT, DEC, KMD, PIC, SND and SPR.";
            File game = new File(getFilesDir(), "game");
            game.mkdirs();
            for (Doc d : children(tree, root)) {
                if (d.dir && DIRS.contains(d.name)) {
                    File sub = new File(game, d.name);
                    sub.mkdirs();
                    for (Doc f : children(tree, d.id)) if (!f.dir) copy(tree, f.id, new File(sub, f.name));
                } else if (!d.dir && d.name.equals("INTRO.DAT")) copy(tree, d.id, new File(game, "INTRO.DAT"));
            }
            return hasData(game) ? null : "DAT/DATA01.BIN is missing from the selected folder.";
        } catch (Exception e) {
            return "Copy failed: " + e.getMessage();
        }
    }
}
