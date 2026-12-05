#!/bin/bash
# Prepares the Android project in android-build/ (SDL2 template + the game). Used by CI.
#   tools/android_prepare.sh phone   -> Android phone/tablet APK (nl.yf.pixelquest)
#   tools/android_prepare.sh quest   -> Meta Quest flatscreen APK (a normal 2D window in the headset)
set -e
KIND=${1:-phone}
[ -d sdl ] || git clone -q --depth 1 -b release-2.30.9 https://github.com/libsdl-org/SDL.git sdl
P=android-build
rm -rf $P
cp -r sdl/android-project $P
sed -i "s#mavenCentral()#mavenCentral(); maven { url 'https://maven-central.storage-download.googleapis.com/maven2/' }#g" $P/build.gradle
J=$P/app/jni
rm -rf $J/src $J/SDL $J/CMakeLists.txt
ln -s "$PWD/sdl" $J/SDL
mkdir -p $J/src
cp src/*.c src/*.h $J/src/
cp android/jni/Android.mk android/jni/Application.mk $J/
cp android/jni/src/Android.mk $J/src/
cp android/build.gradle $P/app/build.gradle
cp android/AndroidManifest.xml $P/app/src/main/AndroidManifest.xml
mkdir -p $P/app/src/main/java/nl/yf/pixelquest
cp android/PQActivity.java $P/app/src/main/java/nl/yf/pixelquest/
NAME="Pixel Quest"
if [ "$KIND" = quest ]; then
  NAME="Pixel Quest (Quest)"
  sed -i 's#<!--QUEST_META-->#<meta-data android:name="com.oculus.supportedDevices" android:value="quest|quest2|questpro|quest3|quest3s" />#' $P/app/src/main/AndroidManifest.xml
  sed -i 's#android:screenOrientation="sensorLandscape"#android:screenOrientation="landscape"#' $P/app/src/main/AndroidManifest.xml
fi
mkdir -p $P/app/src/main/res/values
cat > $P/app/src/main/res/values/strings.xml <<XML
<?xml version="1.0" encoding="utf-8"?>
<resources><string name="app_name">$NAME</string></resources>
XML
rm -rf $P/app/src/main/res/mipmap-*
for d in mdpi:48 hdpi:72 xhdpi:96 xxhdpi:144 xxxhdpi:192; do
  mkdir -p $P/app/src/main/res/mipmap-${d%%:*}
  python3 tools/app_icon.py ${d##*:} $P/app/src/main/res/mipmap-${d%%:*}/ic_launcher.png
done
grep -n "supportedDevices\|screenOrientation" $P/app/src/main/AndroidManifest.xml
