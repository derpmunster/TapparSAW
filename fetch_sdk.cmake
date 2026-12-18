# Fetched at build time, pinned, and kept out of this repository.
# The FL SDK headers belong to Image-Line; they come from the public "fpsdk" crate. You can put
# the files from the official SDK (forum.image-line.com, Developer Arena) in third_party/flsdk instead.
set(TP ${CMAKE_CURRENT_LIST_DIR}/third_party)
if(NOT EXISTS ${TP}/flsdk/fp_plugclass.h)
  file(DOWNLOAD https://static.crates.io/crates/fpsdk/fpsdk-1.0.3.crate ${CMAKE_BINARY_DIR}/fpsdk.tar.gz EXPECTED_HASH SHA256=bddd75860dd531e0b277f1b6aa8bb0df702d45a3005f7ded675964e24804d4ee)
  file(ARCHIVE_EXTRACT INPUT ${CMAKE_BINARY_DIR}/fpsdk.tar.gz DESTINATION ${CMAKE_BINARY_DIR}/fpsdk)
  file(GLOB files ${CMAKE_BINARY_DIR}/fpsdk/fpsdk-1.0.3/src/cxx/fp_*)
  file(COPY ${files} DESTINATION ${TP}/flsdk)
endif()
function(vst3_part repo commit dir)
  if(NOT EXISTS ${TP}/vst3sdk/${dir})
    execute_process(COMMAND git clone -q https://github.com/steinbergmedia/${repo} ${TP}/vst3sdk/${dir} COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND git -C ${TP}/vst3sdk/${dir} checkout -q ${commit} COMMAND_ERROR_IS_FATAL ANY)
  endif()
endfunction()
vst3_part(vst3_base fcf9da0bd27a16f7f03773a3a39822f28f5c8477 base)
vst3_part(vst3_pluginterfaces 4f547e8e102b47de4a8b8aaf343c73b700786372 pluginterfaces)
vst3_part(vst3_public_sdk 586dc5e6c8012c3e4b01c79389375cbe96bdb1da public.sdk)
