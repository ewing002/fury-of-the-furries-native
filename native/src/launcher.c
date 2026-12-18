/* Fury of the Furries' launcher, part of fury.exe: the settings (fury.ini next to the exe), importing the game's files from the player's
 * own copy, and Play. The window itself is port/lui.c, shared by all the ports.
 * Every text is English here and looked up in lang/<code>.txt when it is drawn (port/lang.c). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "port/lui.h"
#include "port/lang.h"
#include "version.hpp"

#define COUNT(a) (int)(sizeof(a) / sizeof((a)[0]))
#define VERSION FURY_VERSION                                 /* the same as src/version.hpp (Android: build_apk.sh reads it too) */


static char dir[MAX_PATH], self[MAX_PATH], ini[MAX_PATH], scene[MAX_PATH], logo[MAX_PATH], langs[MAX_PATH], gamedir[MAX_PATH];
static HANDLE bench_proc;
static int game_ok;
static char status_text[600];

static int exists(const char *f) { return GetFileAttributesA(f) != INVALID_FILE_ATTRIBUTES; }
static void join(char *out, const char *a, const char *b) { snprintf(out, MAX_PATH, "%.*s%s", (int)(MAX_PATH - 1 - strlen(b)), a, b); }

/* the game's files: next to the exe, or where fury.ini gamedir= says */
static void find_paths(void)
{
    char f[MAX_PATH], g[MAX_PATH];
    snprintf(gamedir, sizeof gamedir, "%s", dir);
    join(f, dir, "DAT\\DATA01.BIN");
    game_ok = exists(f);
    if (!game_ok) {
        lui_get_str("gamedir", "", g, sizeof g);
        if (g[0]) {
            snprintf(f, sizeof f, "%.240s\\DAT\\DATA01.BIN", g);
            if (exists(f)) { game_ok = 1; snprintf(gamedir, sizeof gamedir, "%.250s\\", g); }
        }
    }
}

static int ready(void) { return game_ok && !bench_proc; }
static const char *status(void)
{
    if (status_text[0]) return status_text;
    return game_ok ? "Ready to play" : "The game's files are missing: import them from your own copy of the game";
}
static const char *files_note(void)
{
    return game_ok ? "The game's files are here, it can be played." :
        "The game's files are not here yet. Choose your own copy of Fury of the Furries (the folder of the DOS game, or a .zip of it).";
}

/* ------------------------------------------------------------------ starting fury.exe again */
static HANDLE launch(const char *options)
{
    char cmd[MAX_PATH + 64];
    snprintf(cmd, sizeof cmd, "\"%s\" %s", self, options);
    STARTUPINFOA si = { sizeof si };
    PROCESS_INFORMATION pi;
    if (!CreateProcessA(self, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) {
        lui_ask("The game could not be started.", MB_ICONERROR);
        return NULL;
    }
    CloseHandle(pi.hThread);
    return pi.hProcess;
}
static void play(void)
{
    HANDLE p = launch("--play");
    if (!p) return;
    CloseHandle(p);
    lui_close();
}

/* ------------------------------------------------------------------ importing the game's files
 * Every file found in what the player chose (a folder or a .zip, even without its folders) goes where the game wants it, by its name:
 * INTRO.DAT next to the exe, *.KMD -> KMD, DECOR*.LBM -> DEC, SPR*.LBM -> SPR, other .LBM -> PIC, *.IFF -> SND, the game's .BIN and
 * MESSAGES.* -> DAT. The player's own save (GAMEDAT.BIN) and everything else is left alone. */
static int imported, import_err;
static const char *target_folder(const char *name)
{
    const char *dot = strrchr(name, '.');
    if (!dot) return NULL;
    if (!_stricmp(name, "INTRO.DAT")) return "";
    if (!_stricmp(dot, ".KMD")) return "KMD";
    if (!_stricmp(dot, ".IFF")) return "SND";
    if (!_stricmp(dot, ".LBM")) return !_strnicmp(name, "DECOR", 5) ? "DEC" : !_strnicmp(name, "SPR", 3) && _strnicmp(name, "SPRITE", 6) ? "SPR" : "PIC";
    if (!_strnicmp(name, "MESSAGES.", 9)) return "DAT";
    if (!_stricmp(dot, ".BIN") && _stricmp(name, "GAMEDAT.BIN") && (!_strnicmp(name, "DATA", 4) || !_strnicmp(name, "DEMO", 4) || !_stricmp(name, "CDATA.BIN") || !_stricmp(name, "FDATA.BIN") || !_stricmp(name, "SDATA.BIN"))) return "DAT";
    return NULL;
}
static void import_one(const char *path, const char *name)
{
    char up[MAX_PATH], to[MAX_PATH], sub[MAX_PATH];
    snprintf(up, sizeof up, "%s", name);
    _strupr(up);
    const char *t = target_folder(up);
    if (!t) return;
    if (*t) { snprintf(sub, sizeof sub, "%.250s%s", dir, t); CreateDirectoryA(sub, NULL); snprintf(to, sizeof to, "%.250s\\%.60s", sub, up); }
    else snprintf(to, sizeof to, "%.250s%.60s", dir, up);
    if (CopyFileA(path, to, FALSE)) imported++; else import_err++;
}
static void import_tree(const char *folder, int depth, int remove);
static int temp_n;
static void import_zip(const char *path, int depth)
{
    if (depth > 2) return;
    char tmp[MAX_PATH], sys[MAX_PATH], cmd[4 * MAX_PATH];
    GetTempPathA(sizeof sys, sys);
    snprintf(tmp, sizeof tmp, "%.200sfury_import_%lu_%d", sys, GetCurrentProcessId(), temp_n++);
    if (!CreateDirectoryA(tmp, NULL)) return;
    GetSystemDirectoryA(sys, sizeof sys);
    snprintf(cmd, sizeof cmd, "\"%s\\tar.exe\" -xf \"%s\" -C \"%s\"", sys, path, tmp);   /* Windows' own tar.exe unpacks .zip files */
    STARTUPINFOA si = { sizeof si };
    PROCESS_INFORMATION pi;
    if (CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, tmp, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, 60000);
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    }
    import_tree(tmp, depth + 1, 1);
}
static void import_tree(const char *folder, int depth, int remove)     /* remove: a temporary folder made above, deleted afterwards */
{
    char p[MAX_PATH];
    WIN32_FIND_DATAA fd;
    snprintf(p, sizeof p, "%.250s\\*", folder);
    HANDLE h = FindFirstFileA(p, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..") || (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
            if (strlen(folder) + strlen(fd.cFileName) + 2 > sizeof p) continue;
            snprintf(p, sizeof p, "%s\\%s", folder, fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (depth < 6) import_tree(p, depth + 1, remove); }
            else {
                const char *dot = strrchr(fd.cFileName, '.');
                if (dot && !_stricmp(dot, ".zip")) import_zip(p, depth); else import_one(p, fd.cFileName);
                if (remove) DeleteFileA(p);
            }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    if (remove) RemoveDirectoryA(folder);
}
/* what is still missing after an import: "" = nothing */
static const char *check_files(void)
{
    static const char *const need[] = { "DAT\\DATA01.BIN", "DAT\\MESSAGES.ENG", "DEC\\DECOR01.LBM", "KMD\\INTRO2.KMD", "PIC\\FONT.LBM", "PIC\\TINIES.LBM", "SND\\SAMPLE01.IFF", "SPR\\SPR00.LBM" };
    char f[MAX_PATH];
    for (int i = 0; i < COUNT(need); i++) { join(f, dir, need[i]); if (!exists(f)) return "Not all of the game's files are there (DAT, DEC, KMD, PIC, SND and SPR are needed)."; }
    return "";
}
static void after_import(void)
{
    const char *why = !imported ? "No Fury of the Furries files were found in what you chose." : import_err ? "The files could not be written." : check_files();
    find_paths();
    if (!*why) {
        snprintf(status_text, sizeof status_text, "%s", T("The game's files were imported"));
        lui_show_page(0);
    } else status_text[0] = 0;
    lui_redraw();
    if (*why && !getenv("FURY_LAUNCHER_TEST")) lui_ask(why, MB_ICONERROR);
    else if (*why) fprintf(stderr, "%s\n", why);
}
static void import_path(const char *path)
{
    DWORD a = GetFileAttributesA(path);
    HCURSOR old = SetCursor(LoadCursor(NULL, IDC_WAIT));
    imported = import_err = 0;
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) import_tree(path, 0, 0);
    else {
        const char *dot = strrchr(path, '.'), *name = strrchr(path, '\\');
        if (dot && !_stricmp(dot, ".zip")) import_zip(path, 0); else import_one(path, name ? name + 1 : path);
    }
    SetCursor(old);
    after_import();
}
static void import_folder(void)
{
    char path[MAX_PATH];
    lui_stop_countdown();
    BROWSEINFOA b = { 0 };
    b.hwndOwner = lui_window();
    b.lpszTitle = T("The folder of your Fury of the Furries (the DOS game)");
    b.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    LPITEMIDLIST l = SHBrowseForFolderA(&b);
    if (!l) return;
    int ok = SHGetPathFromIDListA(l, path);
    CoTaskMemFree(l);
    if (ok) import_path(path);
}
static void import_zipfile(void)
{
    char file[MAX_PATH] = "";
    lui_stop_countdown();
    OPENFILENAMEA o = { sizeof o };
    o.hwndOwner = lui_window();
    o.lpstrFilter = "Fury of the Furries (*.zip)\0*.zip\0*.*\0*.*\0";
    o.lpstrFile = file; o.nMaxFile = sizeof file;
    o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&o)) import_path(file);
}

/* ------------------------------------------------------------------ benchmark */
static char bench_last[260];
static void read_bench(void)
{
    char f[MAX_PATH], line[260];
    join(f, dir, "benchmark.txt");
    FILE *b = fopen(f, "r");
    if (!b) return;
    while (fgets(line, sizeof line, b)) { line[strcspn(line, "\r\n")] = 0; if (line[0]) strcpy(bench_last, line); }
    fclose(b);
}
static const char *bench_note(void)
{
    static char t[400];
    if (!bench_last[0]) return "The benchmark has not been run yet";
    snprintf(t, sizeof t, "%s: %s", T("Last benchmark"), bench_last);
    return t;
}
static void benchmark(void)
{
    if (!ready()) return;
    lui_stop_countdown();
    if ((bench_proc = launch("--benchmark"))) snprintf(status_text, sizeof status_text, "%s", T("Benchmark is running ..."));
    lui_redraw();
}
/* the target: fury.ini targetfps= ; the game finds the settings itself (main.cpp --tune) and leaves the result in tune.txt */
static int tuning;
static void tune(void)
{
    char o[40];
    if (!ready()) return;
    lui_stop_countdown();
    snprintf(o, sizeof o, "--tune %d", lui_get("targetfps", 60));
    if ((bench_proc = launch(o))) { tuning = 1; snprintf(status_text, sizeof status_text, "%s", T("Measuring the settings ...")); }
    lui_redraw();
}
static void tune_result(void)
{
    static const char *const fn[] = { "Nearest", "Bilinear", "Sharp bilinear", "Bicubic" }, *const en[] = { "None", "Scanlines", "CRT", "CRT curved" };
    char f[MAX_PATH];
    int ok, want, fi, e, fps;
    tuning = 0;
    join(f, dir, "tune.txt");
    FILE *t = fopen(f, "r");
    if (!t) return;
    if (fscanf(t, "%d %d %d %d %d", &ok, &want, &fi, &e, &fps) == 5 && fi >= 0 && fi < 4 && e >= 0 && e < 4)
        snprintf(status_text, sizeof status_text, "%s: %s, %s (%d FPS)", T(ok ? "Set" : "The target cannot be reached; the fastest is set"), T(fn[fi]), T(en[e]), fps);
    fclose(t);
    DeleteFileA(f);
}
static void open_shots(void)
{
    char f[MAX_PATH];
    join(f, dir, "screenshots");
    CreateDirectoryA(f, NULL);
    ShellExecuteA(lui_window(), "open", f, NULL, NULL, SW_SHOWNORMAL);
}
static void open_manual(void)
{
    char f[MAX_PATH];
    join(f, dir, "manual.html");
    lui_stop_countdown();
    ShellExecuteA(lui_window(), "open", f, NULL, NULL, SW_SHOWNORMAL);
}
static void timer(void)
{
    if (bench_proc && WaitForSingleObject(bench_proc, 0) == WAIT_OBJECT_0) {
        CloseHandle(bench_proc); bench_proc = NULL;
        status_text[0] = 0;
        if (tuning) tune_result(); else read_bench();
        lui_redraw();
    }
}

/* ------------------------------------------------------------------ language: the files in lang\ ; fury.ini language=<code>, empty = the system's */
#define MAXLANG 40
static char lang_code[MAXLANG][16] = { "", "en" }, lang_text[MAXLANG][64] = { "System language", "English" };
static const char *lang_names[MAXLANG] = { lang_text[0], lang_text[1] };
static int nlang = 2;
static void find_in(const char *folder)
{
    char pat[MAX_PATH], line[300], code[16];
    WIN32_FIND_DATAA fd;
    join(pat, folder, "\\*.txt");
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        char *dot = strrchr(fd.cFileName, '.');
        int k = 0;
        if (!dot || dot - fd.cFileName > 12 || nlang >= MAXLANG) continue;
        snprintf(code, sizeof code, "%.*s", (int)(dot - fd.cFileName), fd.cFileName);
        while (k < nlang && strcmp(lang_code[k], code)) k++;
        if (k < nlang || !strcmp(code, "template")) continue;
        strcpy(lang_code[nlang], code);
        snprintf(lang_text[nlang], sizeof lang_text[0], "%s", code);
        snprintf(pat, sizeof pat, "%.200s\\%.50s", folder, fd.cFileName);
        FILE *f = fopen(pat, "rb");
        while (f && fgets(line, sizeof line, f)) {           /* its own name: the line  language => Magyar */
            char *to = strstr(line, "=>");
            if (strncmp(line, "language", 8) || !to) continue;
            to += 2 + strspn(to + 2, " \t");
            to[strcspn(to, "\r\n")] = 0;
            if (*to) snprintf(lang_text[nlang], sizeof lang_text[0], "%.60s", to);
            break;
        }
        if (f) fclose(f);
        lang_names[nlang] = lang_text[nlang];
        nlang++;
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}
static lui_item language[];
static void find_languages(void)
{
    char g[MAX_PATH];
    join(g, langs, "\\game");
    nlang = 2;
    find_in(langs); find_in(g);
    language[0].n = nlang;
}
static int get_language(void)
{
    char c[16];
    lui_get_str("language", "", c, sizeof c);
    for (int i = 0; i < nlang; i++) if (!strcmp(c, lang_code[i])) return i;
    return 0;
}
static int game_template(const char *file);
/* The game reads lang\game\<code>.txt: for the language in use it is written out here when it is not there yet */
static void ensure_game_texts(const char *code)
{
    char d[MAX_PATH], f[MAX_PATH];
    if (!*code || !strcmp(code, "system")) code = lang_system();
    if (!strcmp(code, "en") || strlen(code) > 12 || strpbrk(code, "/\\:.")) return;
    snprintf(d, sizeof d, "%.200s\\game", langs);
    CreateDirectoryA(langs, NULL); CreateDirectoryA(d, NULL);
    snprintf(f, sizeof f, "%.200s\\%s.txt", d, code);
    if (!exists(f)) game_template(f);
}
static void set_language(int i) { lui_set_str("language", lang_code[i]); ensure_game_texts(lang_code[i]); lang_load(langs, lang_code[i]); status_text[0] = 0; lui_redraw(); }

/* ---- translating: the game's texts are DAT\MESSAGES.ENG (lines under "txxt" keys). For the languages the original had (de, fr, es, it)
 * the translations are filled in from its own MESSAGES.DEU / FRA / ESP / ITA, line by line under the same key. */
static const char *const more_texts[], *const game_messages[];
static const int nmore, nmessages;
static char *read_all(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long l = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = malloc((size_t)l + 1);
    if (b) { *n = fread(b, 1, (size_t)l, f); b[*n] = 0; }
    fclose(f);
    return b;
}
static void cp437_utf8(const char *in, char *out, int size)   /* the original files' accented letters */
{
    static const unsigned short hi[48] = { 0xC7,0xFC,0xE9,0xE2,0xE4,0xE0,0xE5,0xE7,0xEA,0xEB,0xE8,0xEF,0xEE,0xEC,0xC4,0xC5,0xC9,0xE6,0xC6,0xF4,0xF6,0xF2,0xFB,0xF9,0xFF,0xD6,0xDC,0xA2,0xA3,0xA5,0x20A7,0x192,
                                            0xE1,0xED,0xF3,0xFA,0xF1,0xD1,0xAA,0xBA,0xBF,0x2310,0xAC,0xBD,0xBC,0xA1,0xAB,0xBB };
    int n = 0;
    for (; *in && n < size - 4; in++) {
        unsigned c = (unsigned char)*in, u = c < 0x80 ? c : c - 0x80 < 48 ? hi[c - 0x80] : '?';
        if (u < 0x80) out[n++] = (char)u;
        else if (u < 0x800) { out[n++] = (char)(0xC0 | u >> 6); out[n++] = (char)(0x80 | (u & 63)); }
        else { out[n++] = (char)(0xE0 | u >> 12); out[n++] = (char)(0x80 | (u >> 6 & 63)); out[n++] = (char)(0x80 | (u & 63)); }
    }
    out[n] = 0;
}
/* the line under the key, n-th item; NULL if there is none */
static int line_of(const char *s, const char *key, int n, char *out, int size)
{
    const char *p = strstr(s, key);
    if (!p) return 0;
    p += strlen(key);
    while (*p == '\r' || *p == '\n') { if (*p == '\n') { p++; break; } p++; }
    for (int k = 0; k < n; k++) {
        const char *e = strchr(p, '\n');
        if (!e) return 0;
        p = e + 1;
        if (*p == '\r' || *p == '\n' || !strncmp(p, "txxt", 4) || !*p) return 0;
    }
    int l = (int)strcspn(p, "\r\n");
    if (!l) return 0;
    snprintf(out, size, "%.*s", l, p);
    return 1;
}
static int seen_has(char **seen, int ns, const char *s) { for (int i = 0; i < ns; i++) if (!strcmp(seen[i], s)) return 1; return 0; }
static int game_template(const char *file)
{
    char path[MAX_PATH], code[16] = "", en[600], tr[600], raw[600];
    const char *slash = strrchr(file, '\\'), *name = slash ? slash + 1 : file;
    size_t c = strspn(name, "abcdefghijklmnopqrstuvwxyz");
    if (c >= 2 && c <= 3) snprintf(code, sizeof code, "%.*s", (int)c, name);
    const char *ext = !strcmp(code, "de") ? "DEU" : !strcmp(code, "fr") ? "FRA" : !strcmp(code, "es") ? "ESP" : !strcmp(code, "it") ? "ITA" : NULL;
    FILE *f = fopen(file, "wb");
    if (!f) return 1;
    fprintf(f, "# texts: game\r\n# Write the translations after the arrows, save it as UTF-8, name it after the language (de-game.txt, fr-game.txt ...)\r\n"
               "# and load it with the launcher's button. A line without a translation stays English. Keep the ***x*** marks and the | (new line).\r\nlanguage => \r\n\r\n# the game's own texts\r\n");
    size_t n1 = 0, n2 = 0;
    snprintf(path, sizeof path, "%.250sDAT\\MESSAGES.ENG", gamedir);
    char *eng = read_all(path, &n1), *orig = NULL, **seen = NULL;
    int ns = 0;
    if (ext) { snprintf(path, sizeof path, "%.250sDAT\\MESSAGES.%s", gamedir, ext); orig = read_all(path, &n2); }
    if (eng) {
        seen = calloc(4000, sizeof *seen);
        for (char *k = strstr(eng, "txxt"); k && seen; k = strstr(k + 4, "txxt")) {
            char key[64];
            snprintf(key, sizeof key, "%.*s", (int)strcspn(k, "\r\n"), k);
            if (k > eng && k[-1] != '\n') continue;
            for (int i = 0; i < 400 && line_of(eng, key, i, en, sizeof en); i++) {
                if (seen_has(seen, ns, en) || ns >= 3999) continue;
                seen[ns++] = _strdup(en);
                tr[0] = 0;
                if (strcmp(T(en), en)) snprintf(tr, sizeof tr, "%s", T(en));
                else if (orig && line_of(orig, key, i, raw, sizeof raw)) cp437_utf8(raw, tr, sizeof tr);
                fprintf(f, "%s => %s\r\n", en, tr);
            }
        }
        for (int i = 0; i < ns; i++) free(seen[i]);
        free(seen);
    }
    free(eng); free(orig);
    fprintf(f, "\r\n# messages of the port and touch buttons\r\n");
    for (int i = 0; i < nmessages; i++) fprintf(f, "%s => %s\r\n", game_messages[i], strcmp(T(game_messages[i]), game_messages[i]) ? T(game_messages[i]) : "");
    fclose(f);
    return 0;
}
static void save_texts(int game)
{
    char file[MAX_PATH];
    snprintf(file, sizeof file, game ? "xx-game.txt" : "xx-launcher.txt");
    OPENFILENAMEA o = { sizeof o };
    lui_stop_countdown();
    o.hwndOwner = lui_window();
    o.lpstrFilter = "*.txt\0*.txt\0";
    o.lpstrFile = file; o.nMaxFile = sizeof file; o.lpstrDefExt = "txt";
    o.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameA(&o)) return;
    int bad = game ? game_template(file) : lui_template(file, more_texts, nmore);
    lui_ask(bad ? "The file could not be saved." : "The texts were saved.", bad ? MB_ICONERROR : MB_ICONINFORMATION);
}
static const struct { const char *code, *name; } known[] = {   /* every ISO 639-1 language, by name */
    { "ab", "Abkhazian" }, { "aa", "Afar" }, { "af", "Afrikaans" }, { "ak", "Akan" }, { "sq", "Albanian" },
    { "am", "Amharic" }, { "ar", "Arabic" }, { "an", "Aragonese" }, { "as", "Assamese" }, { "av", "Avaric" },
    { "ay", "Aymara" }, { "az", "Azerbaijani" }, { "bm", "Bambara" }, { "ba", "Bashkir" }, { "eu", "Basque" },
    { "be", "Belarusian" }, { "bn", "Bengali" }, { "bh", "Bihari" }, { "bi", "Bislama" }, { "bs", "Bosnian" },
    { "br", "Breton" }, { "bg", "Bulgarian" }, { "my", "Burmese" }, { "ca", "Catalan" }, { "ch", "Chamorro" },
    { "ce", "Chechen" }, { "ny", "Chichewa" }, { "zh", "Chinese" }, { "cu", "Church Slavic" }, { "cv", "Chuvash" },
    { "kw", "Cornish" }, { "co", "Corsican" }, { "cr", "Cree" }, { "hr", "Croatian" }, { "cs", "Czech" },
    { "da", "Danish" }, { "dv", "Divehi" }, { "nl", "Dutch" }, { "dz", "Dzongkha" }, { "eo", "Esperanto" },
    { "et", "Estonian" }, { "ee", "Ewe" }, { "fo", "Faroese" }, { "fj", "Fijian" }, { "fi", "Finnish" },
    { "fr", "French" }, { "ff", "Fulah" }, { "gl", "Galician" }, { "lg", "Ganda" }, { "ka", "Georgian" },
    { "de", "German" }, { "el", "Greek" }, { "gn", "Guarani" }, { "gu", "Gujarati" }, { "ht", "Haitian Creole" },
    { "ha", "Hausa" }, { "he", "Hebrew" }, { "hi", "Hindi" }, { "ho", "Hiri Motu" }, { "hu", "Hungarian" },
    { "is", "Icelandic" }, { "io", "Ido" }, { "ig", "Igbo" }, { "id", "Indonesian" }, { "ia", "Interlingua" },
    { "ie", "Interlingue" }, { "iu", "Inuktitut" }, { "ik", "Inupiaq" }, { "ga", "Irish" }, { "it", "Italian" },
    { "ja", "Japanese" }, { "jv", "Javanese" }, { "kl", "Kalaallisut" }, { "kn", "Kannada" }, { "kr", "Kanuri" },
    { "ks", "Kashmiri" }, { "kk", "Kazakh" }, { "km", "Khmer" }, { "ki", "Kikuyu" }, { "rw", "Kinyarwanda" },
    { "rn", "Kirundi" }, { "kv", "Komi" }, { "kg", "Kongo" }, { "ko", "Korean" }, { "kj", "Kuanyama" },
    { "ku", "Kurdish" }, { "ky", "Kyrgyz" }, { "lo", "Lao" }, { "la", "Latin" }, { "lv", "Latvian" },
    { "li", "Limburgish" }, { "ln", "Lingala" }, { "lt", "Lithuanian" }, { "lu", "Luba-Katanga" }, { "lb", "Luxembourgish" },
    { "mk", "Macedonian" }, { "mg", "Malagasy" }, { "ms", "Malay" }, { "ml", "Malayalam" }, { "mt", "Maltese" },
    { "gv", "Manx" }, { "mi", "Maori" }, { "mr", "Marathi" }, { "mh", "Marshallese" }, { "mn", "Mongolian" },
    { "na", "Nauru" }, { "nv", "Navajo" }, { "ng", "Ndonga" }, { "ne", "Nepali" }, { "nd", "North Ndebele" },
    { "se", "Northern Sami" }, { "no", "Norwegian" }, { "nb", "Norwegian Bokmal" }, { "nn", "Norwegian Nynorsk" }, { "oc", "Occitan" },
    { "or", "Odia" }, { "oj", "Ojibwa" }, { "om", "Oromo" }, { "os", "Ossetian" }, { "pi", "Pali" },
    { "ps", "Pashto" }, { "fa", "Persian" }, { "pl", "Polish" }, { "pt", "Portuguese" }, { "pa", "Punjabi" },
    { "qu", "Quechua" }, { "ro", "Romanian" }, { "rm", "Romansh" }, { "ru", "Russian" }, { "sm", "Samoan" },
    { "sg", "Sango" }, { "sa", "Sanskrit" }, { "sc", "Sardinian" }, { "gd", "Scottish Gaelic" }, { "sr", "Serbian" },
    { "sn", "Shona" }, { "ii", "Sichuan Yi" }, { "sd", "Sindhi" }, { "si", "Sinhala" }, { "sk", "Slovak" },
    { "sl", "Slovenian" }, { "so", "Somali" }, { "nr", "South Ndebele" }, { "st", "Southern Sotho" }, { "es", "Spanish" },
    { "su", "Sundanese" }, { "sw", "Swahili" }, { "ss", "Swati" }, { "sv", "Swedish" }, { "tl", "Tagalog" },
    { "ty", "Tahitian" }, { "tg", "Tajik" }, { "ta", "Tamil" }, { "tt", "Tatar" }, { "te", "Telugu" },
    { "th", "Thai" }, { "bo", "Tibetan" }, { "ti", "Tigrinya" }, { "to", "Tongan" }, { "ts", "Tsonga" },
    { "tn", "Tswana" }, { "tr", "Turkish" }, { "tk", "Turkmen" }, { "tw", "Twi" }, { "uk", "Ukrainian" },
    { "ur", "Urdu" }, { "ug", "Uyghur" }, { "uz", "Uzbek" }, { "ve", "Venda" }, { "vi", "Vietnamese" },
    { "vo", "Volapuk" }, { "wa", "Walloon" }, { "cy", "Welsh" }, { "fy", "Western Frisian" }, { "wo", "Wolof" },
    { "xh", "Xhosa" }, { "yi", "Yiddish" }, { "yo", "Yoruba" }, { "za", "Zhuang" }, { "zu", "Zulu" } };
#define NKNOWN (int)(sizeof known / sizeof known[0])
static char add_text[NKNOWN + 2][80];
static const char *add_names[NKNOWN + 2];
static void name_in(const char *file, const char *name)      /* "language => " becomes "language => Name" */
{
    static char b[400000];
    FILE *f = fopen(file, "rb");
    size_t n = f ? fread(b, 1, sizeof b - 200, f) : 0, k;
    if (f) fclose(f);
    b[n] = 0;
    char *p = strstr(b, "language => \r\n");
    if (!p) return;
    k = strlen(name);
    memmove(p + 12 + k, p + 12, strlen(p + 12) + 1);
    memcpy(p + 12, name, k);
    if ((f = fopen(file, "wb"))) { fputs(b, f); fclose(f); }
}
static void add_language(int i)
{
    if (i < 1) return;
    const char *code = i == 1 ? lang_system() : known[i - 2].code, *name = code;
    char f[MAX_PATH], g[MAX_PATH];
    for (int k = 0; k < NKNOWN; k++) if (!strcmp(known[k].code, code)) name = known[k].name;
    if (!strcmp(code, "en")) return;
    {
        char q[200];
        snprintf(q, sizeof q, "%s: %s (%s)?", T("Add this language and switch to it"), name, code);
        if (lui_ask(q, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    }
    snprintf(f, sizeof f, "%.200s\\%s.txt", langs, code);
    snprintf(g, sizeof g, "%.200s\\game\\%s.txt", langs, code);
    CreateDirectoryA(langs, NULL);
    snprintf(add_text[0], sizeof add_text[0], "%.200s\\game", langs);
    CreateDirectoryA(add_text[0], NULL);
    if (!exists(f)) { lui_template(f, more_texts, nmore); name_in(f, name); }
    if (!exists(g)) { game_template(g); name_in(g, name); }
    find_languages();
    for (int k = 0; k < nlang; k++) if (!strcmp(lang_code[k], code)) set_language(k);
    snprintf(status_text, sizeof status_text, "%s: %s", T("Language added; its files are in the lang folder"), name);
    snprintf(add_text[0], sizeof add_text[0], "%s", "Choose ...");
    lui_redraw();
}
static void fill_add_names(void)
{
    const char *sys = lang_system(), *sn = sys;
    for (int k = 0; k < NKNOWN; k++) if (!strcmp(known[k].code, sys)) sn = known[k].name;
    snprintf(add_text[0], sizeof add_text[0], "%s", "Choose ...");
    snprintf(add_text[1], sizeof add_text[1], "%s (%s)", sn, sys);
    for (int k = 0; k < NKNOWN; k++) snprintf(add_text[k + 2], sizeof add_text[0], "%s (%s)", known[k].name, known[k].code);
    for (int k = 0; k < NKNOWN + 2; k++) add_names[k] = add_text[k];
}
static int add_get(void) { return 0; }
static void save_launcher_texts(void) { save_texts(0); }
static void save_game_texts(void) { save_texts(1); }
/* de-launcher.txt / de-game.txt / de.txt; which of the two it is says its first line */
static int import_texts(const char *file)
{
    static char b[400000];
    char code[16], to[MAX_PATH], *t;
    const char *name = file;
    for (const char *p = file; *p; p++) if (*p == '\\' || *p == '/') name = p + 1;
    size_t c = strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"), n;
    if (c < 2 || c > 3 || !strncmp(name, "xx", 2)) return 0;
    snprintf(code, sizeof code, "%.*s", (int)c, name);
    _strlwr(code);
    FILE *f = fopen(file, "rb");
    if (!f) return 0;
    n = fread(b, 1, sizeof b - 1, f);
    b[n] = 0;
    fclose(f);
    if (!strstr(b, "=>")) return 0;
    t = strstr(b, "texts:");
    int game = t ? !strncmp(t + 6, " game", 5) : strstr(name, "game") != NULL;
    CreateDirectoryA(langs, NULL);
    snprintf(to, sizeof to, "%.200s\\game", langs);
    CreateDirectoryA(to, NULL);
    snprintf(to, sizeof to, "%.200s%s\\%s.txt", langs, game ? "\\game" : "", code);
    if (!CopyFileA(file, to, FALSE)) return 0;
    find_languages();
    for (int i = 0; i < nlang; i++) if (!strcmp(lang_code[i], code)) set_language(i);
    return 1;
}
static void load_texts(void)
{
    char file[MAX_PATH] = "";
    OPENFILENAMEA o = { sizeof o };
    lui_stop_countdown();
    o.hwndOwner = lui_window();
    o.lpstrFilter = "*.txt\0*.txt\0";
    o.lpstrFile = file; o.nMaxFile = sizeof file;
    o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameA(&o)) return;
    int ok = import_texts(file);
    lui_ask(ok ? "The translation was loaded." : "This is not a translation. The name of the file has to start with the code of the language (de-launcher.txt, de-game.txt).", ok ? MB_ICONINFORMATION : MB_ICONERROR);
}

/* ------------------------------------------------------------------ settings */
static int is_window(void) { return !lui_get("fullscreen", 0); }
static int is_full(void) { return lui_get("fullscreen", 0); }
static int has_effect(void) { return lui_get("effect", 0) > 0; }
static int is_curved(void) { return lui_get("effect", 0) == 3; }
static int has_sound(void) { return lui_get("sound", 1); }

static int fsw[64], fsh[64], nfs = 1;                        /* entry 0: the desktop resolution */
static char mode_text[64][40], size_text[7][40];
static const char *mode_names[64], *size_names[7];
static int get_mode(void)
{
    int w = lui_get("fs_width", 0), h = lui_get("fs_height", 0);
    for (int i = 1; i < nfs; i++) if (fsw[i] == w && fsh[i] == h) return i;
    return 0;
}
static void set_mode(int i) { lui_set("fs_width", fsw[i]); lui_set("fs_height", fsh[i]); }
static void fill_modes(void)
{
    DEVMODEA dm = { .dmSize = sizeof dm };
    for (int i = 0; EnumDisplaySettingsA(NULL, i, &dm) && nfs < 64; i++) {
        if (dm.dmPelsWidth < 640 || dm.dmPelsHeight < 480 || dm.dmBitsPerPel < 24) continue;
        int at = 1, dup = 0;
        for (; at < nfs; at++) {
            if (fsw[at] == (int)dm.dmPelsWidth && fsh[at] == (int)dm.dmPelsHeight) { dup = 1; break; }
            if (fsw[at] > (int)dm.dmPelsWidth || (fsw[at] == (int)dm.dmPelsWidth && fsh[at] > (int)dm.dmPelsHeight)) break;
        }
        if (dup) continue;
        memmove(&fsw[at + 1], &fsw[at], (nfs - at) * sizeof(int)); memmove(&fsh[at + 1], &fsh[at], (nfs - at) * sizeof(int));
        fsw[at] = (int)dm.dmPelsWidth; fsh[at] = (int)dm.dmPelsHeight; nfs++;
    }
    for (int i = 0; i < nfs; i++) {
        snprintf(mode_text[i], sizeof mode_text[i], i ? "%d x %d" : "Desktop resolution", fsw[i], fsh[i]);
        mode_names[i] = mode_text[i];
    }
    for (int i = 0; i < 7; i++) {
        snprintf(size_text[i], sizeof size_text[i], i ? "%dx  (%d x %d)" : "Largest that fits", i, 320 * i, 240 * i);
        size_names[i] = size_text[i];
    }
}

/* every addition to the original switched off: filters, effects, the wide playfield and the other aspects, FPS, the level select */
static void original(void)
{
    static const struct { const char *key; int v; } off[] = { { "filter", 0 }, { "effect", 0 }, { "aspect", 0 }, { "fps", 0 }, { "levelselect", 0 }, { "intro", 1 } };
    for (int i = 0; i < COUNT(off); i++) lui_set(off[i].key, off[i].v);
    lui_stop_countdown();
    snprintf(status_text, sizeof status_text, "%s", T("Original settings: every addition is switched off"));
    lui_redraw();
}
static void reset_all(void)
{
    lui_stop_countdown();
    if (lui_ask("Set everything back to its default, the keys and controller buttons too?", MB_YESNO | MB_ICONQUESTION) == IDYES) lui_reset();
}

static const char *const window_full[] = { "Window", "Fullscreen" };
static const char *const aspects[] = { "4:3 (the original monitor)", "8:5 (square pixels)", "Whole-number scale", "Fill the screen", "16:9 wide playfield", "21:9 wide playfield" };
static const char *const filters[] = { "Nearest", "Sharp bilinear", "Bilinear", "Bicubic" };
static const int filter_values[] = { 0, 2, 1, 3 };
static const char *const effects[] = { "None", "Scanlines", "CRT", "CRT curved" };
static const char *const autos[] = { "Off", "3", "5", "10", "15", "20", "30", "60" };
static const int auto_values[] = { 0, 3, 5, 10, 15, 20, 30, 60 };
static const char *const targets[] = { "35", "60", "75", "90", "120", "144", "165", "240" };
static const int target_values[] = { 35, 60, 75, 90, 120, 144, 165, 240 };

static const char *pad_note(void)
{
    static char t[200];
    if (!lui_pad_name()[0]) return "No controller found (it can be connected at any time)";
    snprintf(t, sizeof t, "%s: %s", T("Connected"), lui_pad_name());
    return t;
}

static lui_item display[] = {
    { LUI_SEG, "Mode", "F11 or Alt+Enter switches in the game.", "fullscreen", 0, window_full, NULL, 2 },
    { LUI_DROP, "Window size", "A 4:3 window, in whole multiples of 320 x 240.", "scale", 0, size_names, NULL, 7, .enabled = is_window },
    { LUI_DROP, "Fullscreen resolution", "The desktop resolution is borderless and switches at once.", NULL, 0, mode_names, NULL, 1, .enabled = is_full, .get = get_mode, .set = set_mode },
    { LUI_DROP, "Aspect ratio", "4:3 is the original. The wide playfields show more of the level, without stretching; the menus stay 4:3.", "aspect", 0, aspects, NULL, 6 },
    { LUI_SEG, "Scaling filter", "Nearest is the original look. In the game: Insert / Delete.", "filter", 0, filters, filter_values, 4 },
    { LUI_SEG, "Screen effect", "In the game: Home / End.", "effect", 0, effects, NULL, 4 },
    { LUI_SLIDER, "Effect strength", "How dark it is between the picture lines. In the game: Page Up / Page Down.", "scanlines", 60, .max = 100, .step = 5, .unit = "%", .enabled = has_effect },
    { LUI_SLIDER, "Curvature", "How much the curved CRT screen bends. In the game: Shift + Page Up / Page Down.", "curve", 50, .max = 100, .step = 5, .unit = "%", .enabled = is_curved },
    { LUI_TOGGLE, "Vertical sync", "Off: no waiting for the screen (the game keeps its own pace).", "vsync", 1, .half = 1 },
    { LUI_TOGGLE, "Show FPS", "Frames per second in the corner. The game itself runs at 35. In the game: Ctrl+F11.", "fps", 0, .half = 1 },
};
static lui_item sound[] = {
    { LUI_TOGGLE, "Sound", "M switches it in the game.", "sound", 1 },
    { LUI_SLIDER, "Volume", "In the game: Ctrl+Up / Ctrl+Down.", "volume", 100, .max = 100, .step = 5, .unit = "%", .enabled = has_sound },
    { LUI_SLIDER, "Music", "The AdLib music, against the sound effects.", "music", 100, .max = 100, .step = 5, .unit = "%", .enabled = has_sound },
    { LUI_NOTE, "The game's own menu can switch the music style and the sound effects too." },
};
static lui_item keyboard[] = {
#define KEY(label, k, d) { LUI_KEY, label, "Click, then press a key. Right click: no key. The arrows, WASD, Space and Enter always work too.", k, .sdef = d, .half = 1 }
    KEY("Walk left", "key_left", "Left"), KEY("Walk right", "key_right", "Right"), KEY("Jump", "key_jump", "Up"), KEY("Down / change furry", "key_down", "Down"),
    KEY("Fire / use", "key_fire", "Left Ctrl"),
    { LUI_NOTE, "Esc: the game's menu", .half = 1 }, { LUI_NOTE, "M: sound on / off", .half = 1 },
    { LUI_NOTE, "F11: fullscreen, Ctrl+F11: FPS", .half = 1 }, { LUI_NOTE, "F12: screenshot", .half = 1 },
    { LUI_NOTE, "Insert / Delete: filter", .half = 1 }, { LUI_NOTE, "Home / End: effect", .half = 1 },
    { LUI_NOTE, "Page Up / Down: effect strength", .half = 1 }, { LUI_NOTE, "Ctrl+Up / Down: volume", .half = 1 },
    { LUI_NOTE, "L in the main menu: level select", .half = 1 },
};
static lui_item controller[] = {
    { LUI_NOTE, .text = pad_note },
#define PAD(label, k, d) { LUI_PAD, label, "Click (A), then press the button. Right click: one more button for the same action.", k, .sdef = d, .group = 0, .half = 1 }
    PAD("Jump", "pad_jump", "a"), PAD("Fire / use", "pad_fire", "x,righttrigger"),
    PAD("Menu (Esc)", "pad_start", "start"), PAD("Back", "pad_back", "b"),
    { LUI_NOTE, "Walk: the d-pad or the left stick. Down: change furry.", .half = 1 }, { LUI_NOTE, "Y in the main menu: level select", .half = 1 },
    { LUI_SLIDER, "Dead zone", "The part around the middle where the stick does nothing.", "deadzone", 25, .min = 10, .max = 90, .step = 5, .unit = "%" },
};
static lui_item game[] = {
    { LUI_TOGGLE, "The original intro", "The Kalisto intro with its films (INTRO.DAT) before the menu. Any key skips it.", "intro", 1, .half = 1 },
    { LUI_TOGGLE, "Level select", "L (or Y) in the main menu: any level of the map. An addition.", "levelselect", 1, .half = 1 },
    { LUI_SEG, "Start by itself after (s)", "Seconds without any input.", "autostart", 10, autos, auto_values, 8 },
    { LUI_SEG, "Target FPS", "What the button below aims at. The game itself runs at 35 frames per second; more is headroom.", "targetfps", 60, targets, target_values, 8 },
    { LUI_BUTTON, "Tune the settings to it", "Tries the filters and effects one after the other and keeps the finest that holds the target (about a minute).", .action = tune, .enabled = ready, .half = 1 },
    { LUI_BUTTON, "Original", "Switches every addition off: filters, effects, the wide playfield, FPS, the level select.", .action = original, .half = 1 },
    { LUI_BUTTON, "Reset all settings", "Everything back to its default, the keys and buttons too.", .action = reset_all, .half = 1 },
    { LUI_BUTTON, "Run benchmark", "The first demo at full speed, with the display settings chosen here.", .action = benchmark, .enabled = ready, .half = 1 },
    { LUI_BUTTON, "Open screenshots folder", "F12 in the game saves the picture there.", .action = open_shots, .half = 1 },
    { LUI_BUTTON, "Open the manual", "All the keys, the additions and how to switch them off (manual.html).", .action = open_manual, .half = 1 },
    { LUI_NOTE, .text = bench_note },
};
static lui_item language[] = {
    { LUI_DROP, "Language", "Language of the launcher and of the game.", NULL, 0, lang_names, NULL, 2, .get = get_language, .set = set_language },
    { LUI_DROP, "Add a language", "The Windows language is the first choice. Both text files are written to the lang folder, ready to translate.", NULL, 0, add_names, NULL, NKNOWN + 2, .get = add_get, .set = add_language },
    { LUI_BUTTON, "Save the launcher's texts", "All the texts of this window, for translating.", .action = save_launcher_texts, .half = 1 },
    { LUI_BUTTON, "Save the game's texts", "The menus, the level names and the messages of the game, for translating.", .action = save_game_texts, .half = 1 },
    { LUI_BUTTON, "Load a translated file", "Its name tells the language: de-launcher.txt, de-game.txt.", .action = load_texts, .half = 1 },
};
static lui_item files[] = {
    { LUI_NOTE, .text = files_note },
    { LUI_BUTTON, "Import from a folder", "The folder of the DOS game (with DAT, DEC, KMD, PIC, SND, SPR in it). Nothing of the game is included; your files are only read.", .action = import_folder, .half = 1 },
    { LUI_BUTTON, "Import from a .zip", "A .zip of the game's folder.", .action = import_zipfile, .half = 1 },
};
static lui_page pages[] = {
    { "Display", display, COUNT(display) }, { "Sound", sound, COUNT(sound) }, { "Keyboard", keyboard, COUNT(keyboard) },
    { "Controller", controller, COUNT(controller) }, { "Game", game, COUNT(game) }, { "Language", language, COUNT(language) },
    { "Game files", files, COUNT(files) },
};

/* texts that are not in the tables above, for the translators' template (fury.exe --template) */
static const char *const more_texts[] = {
    "Fury of the Furries - DOS, 1993", "Ready to play", "The game's files are missing: import them from your own copy of the game", "The game's files are here, it can be played.",
    "The game's files are not here yet. Choose your own copy of Fury of the Furries (the folder of the DOS game, or a .zip of it).",
    "The game could not be started.", "The benchmark has not been run yet", "Last benchmark", "Benchmark is running ...", "Original settings: every addition is switched off",
    "Set everything back to its default, the keys and controller buttons too?", "No controller found (it can be connected at any time)", "Connected",
    "System language", "Largest that fits", "Desktop resolution", "The game's files were imported", "The folder of your Fury of the Furries (the DOS game)",
    "Not all of the game's files are there (DAT, DEC, KMD, PIC, SND and SPR are needed).", "No Fury of the Furries files were found in what you chose.", "The files could not be written.",
    "Measuring the settings ...", "Set", "The target cannot be reached; the fastest is set",
    "Language added; its files are in the lang folder", "Choose ...", "Add this language and switch to it",
    "The texts were saved.", "The file could not be saved.", "The translation was loaded.",
    "This is not a translation. The name of the file has to start with the code of the language (de-launcher.txt, de-game.txt)." };
static const int nmore = COUNT(more_texts);
/* what the port itself writes on the game's picture */
static const char *const game_messages[] = {
    "Filter", "Effect", "Effect strength", "Curvature", "Volume", "Nearest", "Sharp bilinear", "Bilinear", "Bicubic", "None", "Scanlines", "CRT", "CRT curved",
    "No effect is on (Home)", "Sound on", "Sound off", "Screenshot saved", "The screenshot could not be saved", "DEFAULT", "DONE", "DRAG THE BUTTONS WHERE YOU WANT THEM",
    "- AND +: THE SIZE OF THE ONE TOUCHED LAST", "average", "slowest 1%", "The original game files were not found in:",
    "Import them in the launcher (Game files), or copy the DAT, DEC, KMD, PIC, SND and SPR folders and INTRO.DAT of the original DOS game next to fury.exe.",
    "l  level select", "level select", "level", "left right 1  up down 5|enter start  backspace back" };
static const int nmessages = COUNT(game_messages);

static const char version_text[] = "v" VERSION "  (" __DATE__ ")";

int launcher_main(void)
{
    char code[16];
    GetModuleFileNameA(NULL, self, sizeof self);
    snprintf(dir, sizeof dir, "%s", self);
    char *sl = strrchr(dir, '\\');
    if (sl) sl[1] = 0;
    SetCurrentDirectoryA(dir);
    join(ini, dir, "fury.ini"); join(langs, dir, "lang");
    join(scene, dir, "data\\launcher_scene.bmp"); join(logo, dir, "data\\launcher_logo.bmp");
    lui_app app = { "OpenFury", "Fury of the Furries - DOS, 1993", RGB(255, 150, 40), ini, "fury", scene, { 0 }, logo, { 0 },
                    pages, COUNT(pages), 0, ready, status, play, timer, version_text, "FURY_LAUNCHER_TEST" };
    lui_use(&app);
    find_paths();
    if (!exists(scene)) app.scene = NULL;
    if (!exists(logo)) app.logo = NULL;
    if (!game_ok) app.first_page = COUNT(pages) - 1;
    fill_modes();
    find_languages();
    fill_add_names();
    read_bench();
    display[2].n = nfs;
    lui_use(&app);
    lui_get_str("language", "", code, sizeof code);
    ensure_game_texts(code);
    lang_load(langs, code);
    for (int i = 1; i < __argc; i++) {
        /* tests:  fury.exe --import <folder or .zip>  imports right away */
        if (!strcmp(__argv[i], "--import") && i + 1 < __argc) { import_path(__argv[i + 1]); return game_ok ? 0 : 1; }
        if (!strcmp(__argv[i], "--template")) { char f[MAX_PATH]; join(f, langs, "\\template.txt"); return lui_template(f, more_texts, nmore); }
        if (!strcmp(__argv[i], "--game-template") && i + 1 < __argc) return game_template(__argv[i + 1]);
        if (!strcmp(__argv[i], "--import-texts") && i + 1 < __argc) return !import_texts(__argv[i + 1]);
    }
    return lui_run();
}
