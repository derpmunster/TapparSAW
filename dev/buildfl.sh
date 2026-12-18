# see dev/HANDOFF.md
cd "$(dirname "$0")/.." || exit; ROOT=$PWD
python3 -m ziglang c++ -target x86_64-windows-gnu -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -shared -s -Ithird_party/flsdk fl/TapparSAW_FL.cpp ui/Panel.cpp ui/PlatformWin.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp third_party/flsdk/fp_plugclass.cpp -lgdi32 -luser32 -lgdiplus -lole32 -lcomdlg32 -lshell32 -lwinmm -o /tmp/b/TapparSAW_x64.dll 2>&1 | grep -E "error|warning" | grep -v third_party | head -20
