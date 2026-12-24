# see dev/HANDOFF.md
cd "$(dirname "$0")/.." || exit; ROOT=$PWD
S=third_party/vst3sdk; mkdir -p /tmp/vo
Z="python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -DRELEASE=1 -DNDEBUG -I$S -w"
SRC="base/source/baseiids base/source/fbuffer base/source/fdebug base/source/fobject base/source/fstreamer base/source/fstring base/source/updatehandler base/thread/source/flock pluginterfaces/base/conststringtable pluginterfaces/base/coreiids pluginterfaces/base/funknown pluginterfaces/base/ustring public.sdk/source/common/commoniids public.sdk/source/common/pluginview public.sdk/source/main/dllmain public.sdk/source/main/pluginfactory public.sdk/source/main/moduleinit public.sdk/source/vst/vstsinglecomponenteffect public.sdk/source/vst/vstcomponentbase public.sdk/source/vst/vstbus public.sdk/source/vst/vstinitiids public.sdk/source/vst/vstparameters"
O=""; for f in $SRC; do o=/tmp/vo/$(basename $f).o; [ $o -nt $S/$f.cpp ] || $Z -c $S/$f.cpp -o $o 2>&1 | grep error; O="$O $o"; done
D=/tmp/b/TapparSAW.vst3/Contents/x86_64-win; mkdir -p $D; rm -f /tmp/vo/T.dll /tmp/b/TapparSAW.vst3/Contents/x86_64-win/TapparSAW.vst3 # what does not compile must not be tested as it was before
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -DRELEASE=1 -DNDEBUG -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wno-overloaded-virtual -isystem $S -shared -s vst3/TapparSAW_VST3.cpp ui/Panel.cpp ui/PlatformWin.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp $O -lgdi32 -luser32 -lgdiplus -lole32 -lcomdlg32 -lshell32 -lwinmm -o /tmp/vo/T.dll 2>&1 | grep -E "error|warning|undefined" | grep -v third_party | head -20
cp /tmp/vo/T.dll $D/TapparSAW.vst3 && ls -la $D; mkdir -p $D/../Resources && cp -r vst3/Snapshots $D/../Resources/
