cmake_minimum_required(VERSION 3.20)
project(TapparSAW CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # no redistributable needed
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
include(fetch_sdk.cmake)
add_compile_definitions(_CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES NOMINMAX)
set(OUT ${CMAKE_BINARY_DIR}/out)
set(WINLIBS gdi32 user32 gdiplus ole32 comdlg32 shell32 winmm)

add_library(core STATIC engine/Imprints.cpp engine/AudioFile.cpp ui/Panel.cpp)
target_link_libraries(core PUBLIC ${WINLIBS})

# native FL Studio plugin
add_library(fl MODULE fl/TapparSAW_FL.cpp third_party/flsdk/fp_plugclass.cpp)
target_include_directories(fl PRIVATE third_party/flsdk)
target_link_libraries(fl PRIVATE core)
set_target_properties(fl PROPERTIES PREFIX "" OUTPUT_NAME TapparSAW_x64 LIBRARY_OUTPUT_DIRECTORY "${OUT}/FL Studio/TapparSAW$<0:>")
if(MSVC) # the SDK source expects Windows types to be there already
  set_source_files_properties(third_party/flsdk/fp_plugclass.cpp PROPERTIES COMPILE_OPTIONS "/FIwindows.h;/FImmsystem.h;/FImmreg.h")
endif()

# VST3
set(S third_party/vst3sdk)
add_library(vst3 MODULE vst3/TapparSAW_VST3.cpp
  ${S}/base/source/baseiids.cpp ${S}/base/source/fbuffer.cpp ${S}/base/source/fdebug.cpp ${S}/base/source/fobject.cpp ${S}/base/source/fstreamer.cpp
  ${S}/base/source/fstring.cpp ${S}/base/source/updatehandler.cpp ${S}/base/thread/source/flock.cpp ${S}/pluginterfaces/base/conststringtable.cpp
  ${S}/pluginterfaces/base/coreiids.cpp ${S}/pluginterfaces/base/funknown.cpp ${S}/pluginterfaces/base/ustring.cpp ${S}/public.sdk/source/common/commoniids.cpp
  ${S}/public.sdk/source/common/pluginview.cpp ${S}/public.sdk/source/main/dllmain.cpp ${S}/public.sdk/source/main/pluginfactory.cpp ${S}/public.sdk/source/main/moduleinit.cpp
  ${S}/public.sdk/source/vst/vstsinglecomponenteffect.cpp ${S}/public.sdk/source/vst/vstcomponentbase.cpp ${S}/public.sdk/source/vst/vstbus.cpp
  ${S}/public.sdk/source/vst/vstinitiids.cpp ${S}/public.sdk/source/vst/vstparameters.cpp)
target_include_directories(vst3 PRIVATE ${S})
target_compile_definitions(vst3 PRIVATE $<IF:$<CONFIG:Debug>,DEVELOPMENT=1,RELEASE=1>)
target_link_libraries(vst3 PRIVATE core)
set_target_properties(vst3 PROPERTIES PREFIX "" SUFFIX ".vst3" OUTPUT_NAME TapparSAW LIBRARY_OUTPUT_DIRECTORY "${OUT}/VST3/TapparSAW.vst3/Contents/x86_64-win$<0:>")

enable_testing()
find_package(Threads REQUIRED)
add_executable(EngineTest tests/EngineTest.cpp engine/Imprints.cpp engine/AudioFile.cpp)
target_link_libraries(EngineTest PRIVATE Threads::Threads)
add_test(NAME engine COMMAND EngineTest)
add_executable(FakeHost tests/FakeHost.cpp)
target_include_directories(FakeHost PRIVATE third_party/flsdk)
target_link_libraries(FakeHost PRIVATE ${WINLIBS})
add_test(NAME fl_plugin COMMAND FakeHost $<TARGET_FILE:fl>)
