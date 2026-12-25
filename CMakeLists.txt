cmake_minimum_required(VERSION 3.20)
set(CMAKE_OSX_DEPLOYMENT_TARGET 10.15 CACHE STRING "The oldest macOS the plugins run on, FL Studio's own") # before project(), which fills it in otherwise: the building Mac's version. Xcode 16 is the last that Apple supports for 10.15
project(TapparSAW VERSION 1.18.0 LANGUAGES CXX)
if(APPLE)
  enable_language(OBJCXX)
  add_compile_options(-Werror=unguarded-availability-new) # nothing newer than that without a check
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OBJCXX_STANDARD 17)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_OBJCXX_VISIBILITY_PRESET hidden)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # no redistributable needed
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
include(fetch_sdk.cmake)
if(MSVC)
  add_compile_options(/utf-8 /bigobj)
  option(NAMES "Names in .pdb files beside the programs, so that a crash in a test says where it was. A release goes without" OFF)
  if(NAMES)
    add_compile_options(/Z7)
    add_link_options(/DEBUG /OPT:REF /OPT:ICF) # as small and as fast as without
  endif()
endif()
if(WIN32)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES NOMINMAX)
endif()
set(OUT ${CMAKE_BINARY_DIR}/out)

# the window, once per plugin: Objective-C class names must differ when both are loaded together
function(add_ui target)
  target_sources(${target} PRIVATE ui/Panel.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp)
  if(APPLE)
    target_sources(${target} PRIVATE ui/PlatformMac.mm)
    target_compile_definitions(${target} PRIVATE TAPPARSAW_VIEW=TapparSAWView_${target})
    target_link_libraries(${target} PRIVATE "-framework Cocoa" "-framework AudioToolbox" "-framework CoreFoundation" "-framework CoreMIDI" "-framework CoreText")
  else()
    target_sources(${target} PRIVATE ui/PlatformWin.cpp)
    target_link_libraries(${target} PRIVATE gdi32 user32 gdiplus ole32 comdlg32 shell32 winmm advapi32)
  endif()
endfunction()
if(APPLE)
  set_source_files_properties(ui/Panel.cpp ui/PlatformMac.mm tests/MacPanelTest.mm tests/MacHost.mm PROPERTIES LANGUAGE OBJCXX COMPILE_OPTIONS "-fno-objc-arc;-Wno-deprecated-declarations")
endif()

# --- native FL Studio plugin ---
add_library(fl SHARED fl/TapparSAW_FL.cpp third_party/flsdk/fp_plugclass.cpp)
add_ui(fl)
target_include_directories(fl PRIVATE third_party/flsdk)
set_target_properties(fl PROPERTIES PREFIX "" OUTPUT_NAME TapparSAW_x64) # FL uses this name on Apple Silicon too
foreach(kind LIBRARY RUNTIME)
  set_target_properties(fl PROPERTIES ${kind}_OUTPUT_DIRECTORY "${OUT}/FL Studio/TapparSAW$<0:>")
endforeach()
if(MSVC) # the SDK source expects Windows types to be there already
  set_source_files_properties(third_party/flsdk/fp_plugclass.cpp PROPERTIES COMPILE_OPTIONS "/FIwindows.h;/FImmsystem.h;/FImmreg.h")
endif()

# --- VST3 ---
set(S third_party/vst3sdk)
add_library(vst3 MODULE vst3/TapparSAW_VST3.cpp
  ${S}/base/source/baseiids.cpp ${S}/base/source/fbuffer.cpp ${S}/base/source/fdebug.cpp ${S}/base/source/fobject.cpp ${S}/base/source/fstreamer.cpp
  ${S}/base/source/fstring.cpp ${S}/base/source/updatehandler.cpp ${S}/base/thread/source/flock.cpp ${S}/pluginterfaces/base/conststringtable.cpp
  ${S}/pluginterfaces/base/coreiids.cpp ${S}/pluginterfaces/base/funknown.cpp ${S}/pluginterfaces/base/ustring.cpp ${S}/public.sdk/source/common/commoniids.cpp
  ${S}/public.sdk/source/common/pluginview.cpp ${S}/public.sdk/source/main/pluginfactory.cpp ${S}/public.sdk/source/main/moduleinit.cpp
  ${S}/public.sdk/source/vst/vstsinglecomponenteffect.cpp ${S}/public.sdk/source/vst/vstcomponentbase.cpp ${S}/public.sdk/source/vst/vstbus.cpp
  ${S}/public.sdk/source/vst/vstinitiids.cpp ${S}/public.sdk/source/vst/vstparameters.cpp)
add_ui(vst3)
target_include_directories(vst3 PRIVATE ${S})
target_compile_definitions(vst3 PRIVATE $<IF:$<CONFIG:Debug>,DEVELOPMENT=1,RELEASE=1>)
if(APPLE)
  target_sources(vst3 PRIVATE ${S}/public.sdk/source/main/macmain.cpp)
  set_target_properties(vst3 PROPERTIES BUNDLE TRUE BUNDLE_EXTENSION vst3 OUTPUT_NAME TapparSAW LIBRARY_OUTPUT_DIRECTORY "${OUT}/VST3$<0:>"
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/vst3/Info.plist.in)
  target_link_options(vst3 PRIVATE "-Wl,-exported_symbols_list,${CMAKE_CURRENT_SOURCE_DIR}/${S}/public.sdk/source/main/macexport.exp")
else()
  target_sources(vst3 PRIVATE ${S}/public.sdk/source/main/dllmain.cpp)
  set_target_properties(vst3 PROPERTIES PREFIX "" SUFFIX ".vst3" OUTPUT_NAME TapparSAW LIBRARY_OUTPUT_DIRECTORY "${OUT}/VST3/TapparSAW.vst3/Contents/x86_64-win$<0:>")
endif()
# the window in small, under the names Steinberg gives: Cubase and Nuendo show it in their list of instruments (1.17). Made by dev/pictures/guide.sh
add_custom_command(TARGET vst3 POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/vst3/Snapshots ${OUT}/VST3/TapparSAW.vst3/Contents/Resources/Snapshots)

# --- the standalone app, Windows only (since 1.5.1) ---
if(WIN32)
  add_executable(app WIN32 app/Standalone.cpp app/TapparSAW.rc)
  add_ui(app)
  target_link_libraries(app PRIVATE avrt dwmapi)
  set_target_properties(app PROPERTIES OUTPUT_NAME TapparSAW RUNTIME_OUTPUT_DIRECTORY "${OUT}/Standalone$<0:>")
  if(MSVC)
    target_link_options(app PRIVATE /MANIFEST:NO) # the manifest is in TapparSAW.rc
  endif()
endif()

# --- tests ---
enable_testing()
find_package(Threads REQUIRED)
add_executable(EngineTest tests/EngineTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp)
target_link_libraries(EngineTest PRIVATE Threads::Threads)
add_test(NAME engine COMMAND EngineTest WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
add_executable(PlayerTest tests/PlayerTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp)
target_link_libraries(PlayerTest PRIVATE Threads::Threads)
add_test(NAME player COMMAND PlayerTest)
if(APPLE)
  add_executable(PanelTest tests/MacPanelTest.mm)
  add_ui(PanelTest)
  add_test(NAME window COMMAND PanelTest ${CMAKE_BINARY_DIR}/shot_)
  add_executable(MacHost tests/MacHost.mm) # a pretend FL Studio that plays the FL version (1.17; until then only OpenTest opened it on a Mac)
  target_include_directories(MacHost PRIVATE third_party/flsdk)
  target_link_libraries(MacHost PRIVATE "-framework Cocoa")
  add_test(NAME fl_plugin COMMAND MacHost $<TARGET_FILE:fl> ${CMAKE_BINARY_DIR}/shot_ WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
else()
  add_executable(FakeHost tests/FakeHost.cpp)
  target_include_directories(FakeHost PRIVATE third_party/flsdk)
  target_link_libraries(FakeHost PRIVATE gdi32 user32 ole32 shell32 advapi32)
  add_test(NAME fl_plugin COMMAND FakeHost $<TARGET_FILE:fl>)
  add_executable(AppTest tests/AppTest.cpp) # the standalone app with a pretend sound card
  add_ui(AppTest)
  target_link_libraries(AppTest PRIVATE avrt dwmapi)
  add_test(NAME app COMMAND AppTest)
endif()
add_executable(OpenTest tests/OpenTest.cpp ${S}/pluginterfaces/base/coreiids.cpp ${S}/pluginterfaces/base/funknown.cpp ${S}/public.sdk/source/vst/vstinitiids.cpp)
target_include_directories(OpenTest PRIVATE ${S})
target_compile_definitions(OpenTest PRIVATE $<IF:$<CONFIG:Debug>,DEVELOPMENT=1,RELEASE=1>)
if(APPLE)
  target_link_libraries(OpenTest PRIVATE "-framework CoreFoundation")
  add_test(NAME opens COMMAND OpenTest $<TARGET_FILE:fl> $<TARGET_BUNDLE_DIR:vst3>)
else()
  target_link_libraries(OpenTest PRIVATE shell32 ole32)
  add_test(NAME opens COMMAND OpenTest $<TARGET_FILE:fl> ${OUT}/VST3/TapparSAW.vst3)
endif()
