#!/bin/sh
# Builds the APK without Gradle (offline), with the Android SDK build-tools:
#   javac (SDL2 Java + SetupActivity/FuryActivity) -> d8 -> aapt2 (manifest, res) -> + dex, .so, [game files in assets/fury]
#   -> zipalign -> apksigner (debug key).  Run build_native.sh first.
#   NODATA=1: no game files in the APK (public build; the app asks for the game folder on first start)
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
VER=$(grep 'FURY_VERSION ' ../src/version.hpp | cut -d'"' -f2)       # src/version.hpp is the single place for the version
VC=$(grep FURY_VERSION_CODE ../src/version.hpp | awk '{print $3}')
if [ -n "$NODATA" ]; then NAME=FuryOfTheFurries-$VER-nodata.apk; else NAME=FuryOfTheFurries.apk; fi
O=build/manual
rm -rf $O; mkdir -p $O/classes $O/apk/assets/fury $O/apk/lib

# Java
find "$SDL2_SRC/android-project/app/src/main/java" app/src/main/java -name '*.java' | while read f; do cygpath -m "$f"; done > $O/sources.txt
"$JDK/bin/javac" -nowarn -source 8 -target 8 -bootclasspath "$JAR" -classpath "$JAR;$(cygpath -m $BT/core-lambda-stubs.jar)" -d $O/classes @$O/sources.txt 2>&1 | grep -v "^warning\|^Note:\|warnings\?$" || true
[ -f $O/classes/org/libsdl/app/SDLActivity.class ] && [ -f $O/classes/org/furyport/fury/FuryActivity.class ] && [ -f $O/classes/org/furyport/fury/SetupActivity.class ] || { echo "javac failed"; exit 1; }
"$JDK/bin/jar" cf $O/classes.jar -C $O/classes .
JAVA_HOME="$JDK" cmd //c "$(cygpath -w $BT/d8.bat)" --release --min-api 21 --lib "$(cygpath -w $JAR)" --output "$(cygpath -w $O/apk)" "$(cygpath -w $O/classes.jar)"

# resources + manifest
sed 's#<manifest #<manifest package="org.furyport.fury" #' app/src/main/AndroidManifest.xml > $O/AndroidManifest.xml
"$BT/aapt2.exe" compile --dir app/src/main/res -o $O/res.zip
"$BT/aapt2.exe" link -o $O/base.apk -I "$JAR" --manifest $O/AndroidManifest.xml \
  --min-sdk-version 21 --target-sdk-version 35 --version-code $VC --version-name $VER $O/res.zip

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
  rm -rf $O/apk/assets
fi
cp -r app/jniLibs/* $O/apk/lib/
cp $O/base.apk $O/unaligned.apk
py -I -c "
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
