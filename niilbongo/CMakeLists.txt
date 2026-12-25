# NiilBongo, the drum and percussion companion: built with TapparSAW's settings, SDKs and platform layer.
# Included from the repository's CMakeLists.txt; paths here are relative to this folder.
set(NOUT ${CMAKE_BINARY_DIR}/out-niilbongo)
set(R ${CMAKE_SOURCE_DIR})
set(S ${R}/third_party/vst3sdk)

# the window, once per plugin: Objective-C class names must differ when several are loaded together
function(add_drum_ui target)
  target_sources(${target} PRIVATE ${R}/niilbongo/ui/DrumPanel.cpp ${R}/engine/Imprints.cpp ${R}/engine/Bodies.cpp ${R}/engine/AudioFile.cpp)
  target_compile_definitions(${target} PRIVATE PRODUCT_NAME="NiilBongo")
  if(APPLE)
    target_sources(${target} PRIVATE ${R}/ui/PlatformMac.mm)
    target_compile_definitions(${target} PRIVATE TAPPARSAW_VIEW=NiilBongoView_${target})
    target_link_libraries(${target} PRIVATE "-framework Cocoa" "-framework AudioToolbox" "-framework CoreFoundation" "-framework CoreMIDI" "-framework CoreText") # CoreText: the typeface inside the plugin (ui/MacGdi.h)
  else()
    target_sources(${target} PRIVATE ${R}/ui/PlatformWin.cpp)
    target_link_libraries(${target} PRIVATE gdi32 user32 gdiplus ole32 comdlg32 shell32 winmm advapi32 uuid)
  endif()
endfunction()
if(APPLE)
  set_source_files_properties(ui/DrumPanel.cpp tests/MacPanelTest.mm tests/MacHost.mm PROPERTIES LANGUAGE OBJCXX COMPILE_OPTIONS "-fno-objc-arc;-Wno-deprecated-declarations")
  set_source_files_properties(${R}/ui/PlatformMac.mm PROPERTIES LANGUAGE OBJCXX COMPILE_OPTIONS "-fno-objc-arc;-Wno-deprecated-declarations")
endif()
if(MSVC) # the SDK source expects Windows types to be there already (source properties do not cross folders)
  set_source_files_properties(${R}/third_party/flsdk/fp_plugclass.cpp PROPERTIES COMPILE_OPTIONS "/FIwindows.h;/FImmsystem.h;/FImmreg.h")
endif()

# --- native FL Studio plugin ---
add_library(nb_fl SHARED fl/NiilBongo_FL.cpp ${R}/third_party/flsdk/fp_plugclass.cpp)
add_drum_ui(nb_fl)
target_include_directories(nb_fl PRIVATE ${R}/third_party/flsdk ${R})
set_target_properties(nb_fl PROPERTIES PREFIX "" OUTPUT_NAME NiilBongo_x64)
foreach(kind LIBRARY RUNTIME)
  set_target_properties(nb_fl PROPERTIES ${kind}_OUTPUT_DIRECTORY "${NOUT}/FL Studio/NiilBongo$<0:>")
endforeach()

# --- VST3 ---
add_library(nb_vst3 MODULE vst3/NiilBongo_VST3.cpp
  ${S}/base/source/baseiids.cpp ${S}/base/source/fbuffer.cpp ${S}/base/source/fdebug.cpp ${S}/base/source/fobject.cpp ${S}/base/source/fstreamer.cpp
  ${S}/base/source/fstring.cpp ${S}/base/source/updatehandler.cpp ${S}/base/thread/source/flock.cpp ${S}/pluginterfaces/base/conststringtable.cpp
  ${S}/pluginterfaces/base/coreiids.cpp ${S}/pluginterfaces/base/funknown.cpp ${S}/pluginterfaces/base/ustring.cpp ${S}/public.sdk/source/common/commoniids.cpp
  ${S}/public.sdk/source/common/pluginview.cpp ${S}/public.sdk/source/main/pluginfactory.cpp ${S}/public.sdk/source/main/moduleinit.cpp
  ${S}/public.sdk/source/vst/vstsinglecomponenteffect.cpp ${S}/public.sdk/source/vst/vstcomponentbase.cpp ${S}/public.sdk/source/vst/vstbus.cpp
  ${S}/public.sdk/source/vst/vstinitiids.cpp ${S}/public.sdk/source/vst/vstparameters.cpp)
add_drum_ui(nb_vst3)
target_include_directories(nb_vst3 PRIVATE ${S} ${R})
target_compile_definitions(nb_vst3 PRIVATE $<IF:$<CONFIG:Debug>,DEVELOPMENT=1,RELEASE=1>)
if(APPLE)
  target_sources(nb_vst3 PRIVATE ${S}/public.sdk/source/main/macmain.cpp)
  set_target_properties(nb_vst3 PROPERTIES BUNDLE TRUE BUNDLE_EXTENSION vst3 OUTPUT_NAME NiilBongo LIBRARY_OUTPUT_DIRECTORY "${NOUT}/VST3$<0:>"
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/vst3/Info.plist.in)
  target_link_options(nb_vst3 PRIVATE "-Wl,-exported_symbols_list,${S}/public.sdk/source/main/macexport.exp")
else()
  target_sources(nb_vst3 PRIVATE ${S}/public.sdk/source/main/dllmain.cpp)
  set_target_properties(nb_vst3 PROPERTIES PREFIX "" SUFFIX ".vst3" OUTPUT_NAME NiilBongo LIBRARY_OUTPUT_DIRECTORY "${NOUT}/VST3/NiilBongo.vst3/Contents/x86_64-win$<0:>")
endif()

# --- the standalone app, Windows only ---
if(WIN32)
  add_executable(nb_app WIN32 app/Standalone.cpp app/NiilBongo.rc)
  add_drum_ui(nb_app)
  target_include_directories(nb_app PRIVATE ${R})
  target_link_libraries(nb_app PRIVATE avrt dwmapi)
  set_target_properties(nb_app PROPERTIES OUTPUT_NAME NiilBongo RUNTIME_OUTPUT_DIRECTORY "${NOUT}/Standalone$<0:>")
  if(MSVC)
    target_link_options(nb_app PRIVATE /MANIFEST:NO) # the manifest is in NiilBongo.rc
  endif()
endif()

# --- tests ---
add_executable(NBEngineTest tests/EngineTest.cpp ${R}/engine/Imprints.cpp ${R}/engine/Bodies.cpp ${R}/engine/AudioFile.cpp)
target_link_libraries(NBEngineTest PRIVATE Threads::Threads)
if(MSVC) # 1.0.11: the test's one long main() keeps dozens of kits (34 KB each) and patterns on the stack, and MSVC gives each its own room: past Windows' 1 MB it crashed at once
  target_link_options(NBEngineTest PRIVATE /STACK:16777216)
endif()
add_test(NAME niilbongo_engine COMMAND NBEngineTest)
add_executable(NBStickerTest tests/StickerTest.cpp) # 1.0.13: every factory pad name whole on its sticker
add_test(NAME niilbongo_stickers COMMAND NBStickerTest)
if(APPLE OR WIN32) # the finished files open as in a host: here, on other Macs, and where the installers put them
  add_executable(NBOpenTest tests/OpenTest.cpp ${S}/pluginterfaces/base/coreiids.cpp ${S}/pluginterfaces/base/funknown.cpp ${S}/public.sdk/source/vst/vstinitiids.cpp)
  target_include_directories(NBOpenTest PRIVATE ${S})
  target_compile_definitions(NBOpenTest PRIVATE $<IF:$<CONFIG:Debug>,DEVELOPMENT=1,RELEASE=1>)
  if(APPLE)
    target_link_libraries(NBOpenTest PRIVATE "-framework CoreFoundation")
    add_test(NAME niilbongo_opens COMMAND NBOpenTest $<TARGET_FILE:nb_fl> $<TARGET_BUNDLE_DIR:nb_vst3>)
  else()
    target_link_libraries(NBOpenTest PRIVATE shell32 ole32)
    add_test(NAME niilbongo_opens COMMAND NBOpenTest $<TARGET_FILE:nb_fl> ${NOUT}/VST3/NiilBongo.vst3)
  endif()
endif()
if(APPLE)
  add_executable(NBPanelTest tests/MacPanelTest.mm)
  add_drum_ui(NBPanelTest)
  target_include_directories(NBPanelTest PRIVATE ${R})
  add_test(NAME niilbongo_window COMMAND NBPanelTest ${CMAKE_BINARY_DIR}/nbshot_)
  add_executable(NBMacHost tests/MacHost.mm) # the FL Studio plugin, driven as FL Studio does on a Mac (NBFakeHost is for Windows)
  target_include_directories(NBMacHost PRIVATE ${R}/third_party/flsdk ${R})
  target_link_libraries(NBMacHost PRIVATE "-framework Cocoa")
  add_test(NAME niilbongo_fl_plugin COMMAND NBMacHost $<TARGET_FILE:nb_fl>)
else()
  add_executable(NBFakeHost tests/FakeHost.cpp)
  target_include_directories(NBFakeHost PRIVATE ${R}/third_party/flsdk ${R})
  target_link_libraries(NBFakeHost PRIVATE gdi32 user32 ole32 shell32 advapi32)
  if(MSVC) # 1.0.15: the same as the engine test. The kits in its long main() ask for more than 2 MB when each has its own room
    target_link_options(NBFakeHost PRIVATE /STACK:16777216)
  endif()
  add_test(NAME niilbongo_fl_plugin COMMAND NBFakeHost $<TARGET_FILE:nb_fl>)
  if(WIN32) # what the window opens beside itself: messages, the window to pick a file, the clipboard, Explorer, a sound dragged out (on a Mac: NBPanelTest)
    add_executable(NBWinPanelTest tests/WinPanelTest.cpp)
    add_drum_ui(NBWinPanelTest)
    target_include_directories(NBWinPanelTest PRIVATE ${R})
    target_link_libraries(NBWinPanelTest PRIVATE oleaut32)
    add_test(NAME niilbongo_window COMMAND NBWinPanelTest)
    # 1.0.14: the VST3 in a stand-in host
    add_executable(NBVst3Host tests/Vst3Host.cpp ${S}/pluginterfaces/base/coreiids.cpp ${S}/pluginterfaces/base/funknown.cpp
      ${S}/public.sdk/source/common/commonstringconvert.cpp ${S}/public.sdk/source/common/memorystream.cpp ${S}/public.sdk/source/common/threadchecker_win32.cpp
      ${S}/public.sdk/source/vst/hosting/connectionproxy.cpp ${S}/public.sdk/source/vst/hosting/eventlist.cpp ${S}/public.sdk/source/vst/hosting/hostclasses.cpp
      ${S}/public.sdk/source/vst/hosting/module.cpp ${S}/public.sdk/source/vst/hosting/module_win32.cpp ${S}/public.sdk/source/vst/hosting/parameterchanges.cpp
      ${S}/public.sdk/source/vst/hosting/pluginterfacesupport.cpp ${S}/public.sdk/source/vst/hosting/plugprovider.cpp
      ${S}/public.sdk/source/vst/utility/stringconvert.cpp ${S}/public.sdk/source/vst/vstinitiids.cpp)
    target_include_directories(NBVst3Host PRIVATE ${S} ${R})
    target_compile_definitions(NBVst3Host PRIVATE $<IF:$<CONFIG:Debug>,DEVELOPMENT=1,RELEASE=1>)
    target_link_libraries(NBVst3Host PRIVATE gdi32 user32 ole32 shell32 advapi32)
    if(MSVC)
      target_link_options(NBVst3Host PRIVATE /STACK:16777216)
    endif()
    add_test(NAME niilbongo_vst3 COMMAND NBVst3Host ${NOUT}/VST3/NiilBongo.vst3)
  endif()
endif()
