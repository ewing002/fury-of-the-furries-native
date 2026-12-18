#!/bin/sh
# Builds the APK without Gradle (offline), with the Android SDK build-tools:
#   javac (SDL2 Java + org/portui launcher + LauncherActivity/FuryActivity/PlayMenu) -> d8 -> aapt2 (manifest, res, the drawn icon)
#   -> + dex, .so, the launcher's picture, languages and manual, [game files in assets/fury]
#   -> zipalign -> apksigner (debug key).  Run build_native.sh first.
#   NODATA=1: no game files in the APK (public build; the launcher imports them from the player's own copy)
#   GAME=<folder with the original game files> (only without NODATA)
set -e
cd "$(dirname "$0")"
SDK=${SDK:-/c/Android}
BT=$SDK/build-tools/36.0.0
JAR=$SDK/platforms/android-35/android.jar
SDL2_SRC=${SDL2_SRC:-/d/ai/workdir/tristan/SDL2}
GAME=${GAME:-"/d/ai/visszaforditasok/Fury of the Furries"}
JDK=${JDK:-"/c/Program Files/Eclipse Adoptium/jdk-17.0.17.10-hotspot"}
KS=${KS:-$HOME/.android/debug.keystore}
OUT=${OUT:-"/d/ai/compiled/Fury of the Furries"}
PY=${PY:-/c/Users/pmiha/AppData/Local/Python/pythoncore-3.14-64/python.exe}
VER=$(grep 'FURY_VERSION ' ../src/version.hpp | cut -d'"' -f2)       # src/version.hpp is the single place for the version
VC=$(grep FURY_VERSION_CODE ../src/version.hpp | awk '{print $3}')
if [ -n "$NODATA" ]; then NAME=FuryOfTheFurries-$VER-nodata.apk; else NAME=FuryOfTheFurries.apk; fi
O=build/manual
rm -rf $O; mkdir -p $O/classes $O/apk/assets/fury $O/apk/lib

# Java
find "$SDL2_SRC/android-project/app/src/main/java" app/src/main/java -name '*.java' | while read f; do cygpath -m "$f"; done > $O/sources.txt
"$JDK/bin/javac" -encoding UTF-8 -nowarn -source 8 -target 8 -bootclasspath "$JAR" -classpath "$JAR;$(cygpath -m $BT/core-lambda-stubs.jar)" -d $O/classes @$O/sources.txt 2>&1 | grep -v "^warning\|^Note:\|warnings\?$" || true
[ -f $O/classes/org/libsdl/app/SDLActivity.class ] && [ -f $O/classes/org/furyport/fury/FuryActivity.class ] && [ -f $O/classes/org/furyport/fury/LauncherActivity.class ] || { echo "javac failed"; exit 1; }
"$JDK/bin/jar" cf $O/classes.jar -C $O/classes .
JAVA_HOME="$JDK" cmd //c "$(cygpath -w $BT/d8.bat)" --release --min-api 24 --lib "$(cygpath -w $JAR)" --output "$(cygpath -w $O/apk)" "$(cygpath -w $O/classes.jar)"

# resources + manifest
sed 's#<manifest #<manifest package="org.furyport.fury" #' app/src/main/AndroidManifest.xml > $O/AndroidManifest.xml
# the icon: an own drawing (tools/make_art.py, from code), kept in art/
[ -f ../art/launcher_logo.bmp ] || "$PY" -I ../tools/make_art.py
cp -r app/src/main/res $O/res
cp -r ../art/android/res/. $O/res/
"$BT/aapt2.exe" compile --dir $O/res -o $O/res.zip
"$BT/aapt2.exe" link -o $O/base.apk -I "$JAR" --manifest $O/AndroidManifest.xml \
  --min-sdk-version 24 --target-sdk-version 35 --version-code $VC --version-name $VER $O/res.zip

# game files (assets/fury + files.txt list; the program copies them to internal storage on first start)
if [ -z "$NODATA" ]; then
  : > $O/apk/assets/fury/files.txt
  for d in DAT DEC KMD PIC SND SPR; do
    mkdir -p $O/apk/assets/fury/$d
    for f in "$GAME/$d"/*; do [ -f "$f" ] || continue; n=$(basename "$f"); cp "$f" $O/apk/assets/fury/$d/; echo "$d/$n" >> $O/apk/assets/fury/files.txt; done
  done
  cp "$GAME/INTRO.DAT" $O/apk/assets/fury/; echo "INTRO.DAT" >> $O/apk/assets/fury/files.txt
  echo "# $(date +%Y%m%d%H%M%S)" >> $O/apk/assets/fury/files.txt
else
  rm -rf $O/apk/assets/fury
fi
# the launcher's picture (own drawing), the languages, the text lists for translators and the manual
mkdir -p $O/apk/assets/data $O/apk/assets/lang
cp ../art/launcher_scene.bmp ../art/launcher_logo.bmp $O/apk/assets/data/
cp -r ../lang/. $O/apk/assets/lang/
cp ../docs/manual.html $O/apk/assets/
"$PY" -I ../tools/lang_templates.py "$(cygpath -w $O/apk/assets)"
cp -r app/jniLibs/* $O/apk/lib/
cp $O/base.apk $O/unaligned.apk
"$PY" -I -c "
import zipfile, os, sys
z = zipfile.ZipFile(sys.argv[1], 'a')
root = sys.argv[2]
for d, _, fs in os.walk(root):
    for f in fs:
        p = os.path.join(d, f); a = os.path.relpath(p, root).replace(os.sep, '/')
        z.write(p, a, zipfile.ZIP_STORED if a.startswith('lib/') else zipfile.ZIP_DEFLATED)
z.close()" "$(cygpath -w $O/unaligned.apk)" "$(cygpath -w $O/apk)"

"$BT/zipalign.exe" -f -p 4 $O/unaligned.apk $O/aligned.apk
if [ ! -f "$KS" ]; then
  mkdir -p "$(dirname "$KS")"
  "$JDK/bin/keytool" -genkeypair -keystore "$KS" -storepass android -keypass android -alias androiddebugkey \
    -dname "CN=Android Debug,O=Android,C=US" -keyalg RSA -keysize 2048 -validity 10000 > /dev/null 2>&1
fi
JAVA_HOME="$JDK" cmd //c "$(cygpath -w $BT/apksigner.bat)" sign --ks "$(cygpath -w $KS)" --ks-pass pass:android \
  --out "$(cygpath -w $O/$NAME)" "$(cygpath -w $O/aligned.apk)"
JAVA_HOME="$JDK" cmd //c "$(cygpath -w $BT/apksigner.bat)" verify "$(cygpath -w $O/$NAME)"
mkdir -p "$OUT"
cp $O/$NAME "$OUT/$NAME"
ls -la "$OUT/$NAME"
