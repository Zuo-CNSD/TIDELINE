#!/bin/sh
set -eu
APP=Build/Tideline.app
R="$APP/Contents/Resources"
mkdir -p "$R" "$APP/Contents/MacOS"
cp Tools/Info.plist "$APP/Contents/Info.plist"
plutil -lint "$APP/Contents/Info.plist"
cp Build/Tideline "$APP/Contents/MacOS/Tideline"
for d in Shaders Maps Audio; do
    if [ -d "Resources/$d" ]; then
        mkdir -p "$R/$d"
        rsync -a --delete "Resources/$d/" "$R/$d/"
    fi
done
if [ ! -f "Build/Tideline.icns" ] || [ "Resources/Icon.png" -nt "Build/Tideline.icns" ]; then
    I=Build/Tideline.iconset
    mkdir -p "$I"
    for n in 16 32 128 256 512; do
        sips -z $n $n Resources/Icon.png --out "$I/icon_${n}x${n}.png" >/dev/null
        n2=$((n*2))
        sips -z $n2 $n2 Resources/Icon.png --out "$I/icon_${n}x${n}@2x.png" >/dev/null
    done
    clang++ -std=c++17 Tools/icon.cpp -o Build/icon
    Build/icon
fi
cp Build/Tideline.icns "$R/Tideline.icns"
codesign --force --sign - --timestamp=none "$APP"
codesign --verify --deep --strict "$APP"
du -sh "$APP"
