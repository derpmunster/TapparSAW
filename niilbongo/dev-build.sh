# Cross-compiles NiilBongo for Windows on Linux into /tmp/b (see dev/HANDOFF.md for the tools). usage: bash niilbongo/dev-build.sh [fl] [vst] [app]
cd "$(dirname "$0")/.." || exit; mkdir -p /tmp/b /tmp/vo
Z="python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -DPRODUCT_NAME=\"NiilBongo\" -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers"
UI="niilbongo/ui/DrumPanel.cpp ui/PlatformWin.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp"
LIBS="-lgdi32 -luser32 -lgdiplus -lole32 -lcomdlg32 -lshell32 -lwinmm -ladvapi32 -luuid"
python3 dev/names.py $(ls niilbongo/{engine,ui,fl,vst3,app,tests}/*.{h,cpp} 2>/dev/null) # names that only Microsoft's compiler stops at
for what in ${@:-fl vst app}; do case $what in
fl) $Z -shared -s -Ithird_party/flsdk niilbongo/fl/NiilBongo_FL.cpp $UI third_party/flsdk/fp_plugclass.cpp $LIBS -o /tmp/b/NiilBongo_x64.dll 2>&1 | grep -E "error|warning" | grep -v third_party | head -30;;
vst) S=third_party/vst3sdk; O=$(ls /tmp/vo/*.o 2>/dev/null | tr '\n' ' '); [ -n "$O" ] || { bash dev/buildvst.sh >/dev/null 2>&1; O=$(ls /tmp/vo/*.o | tr '\n' ' '); }
   D=/tmp/b/NiilBongo.vst3/Contents/x86_64-win; mkdir -p $D
   $Z -DRELEASE=1 -DNDEBUG -Wno-overloaded-virtual -isystem $S -shared -s niilbongo/vst3/NiilBongo_VST3.cpp $UI $O $LIBS -o $D/NiilBongo.vst3 2>&1 | grep -E "error|warning|undefined" | grep -v third_party | head -30;;
app) $Z -s -municode -Wl,--subsystem,windows niilbongo/app/Standalone.cpp niilbongo/app/NiilBongo.rc $UI $LIBS -lavrt -ldwmapi -o /tmp/b/NiilBongo.exe 2>&1 | grep -E "error|warning" | grep -v third_party | head -30;;
esac; done
