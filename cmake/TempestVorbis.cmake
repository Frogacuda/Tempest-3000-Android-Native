# Small static encoder dependency, used only for importing uncompressed music.
set(T3K_OGG "${CMAKE_SOURCE_DIR}/third_party/libogg-1.3.5")
set(T3K_VORBIS "${CMAKE_SOURCE_DIR}/third_party/libvorbis-1.3.7")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/audio-config/ogg")
file(WRITE "${CMAKE_BINARY_DIR}/audio-config/ogg/config_types.h"
  "#pragma once\n#include <stdint.h>\ntypedef int16_t ogg_int16_t;\ntypedef uint16_t ogg_uint16_t;\ntypedef int32_t ogg_int32_t;\ntypedef uint32_t ogg_uint32_t;\ntypedef int64_t ogg_int64_t;\ntypedef uint64_t ogg_uint64_t;\n")
add_library(t3k_ogg STATIC "${T3K_OGG}/src/bitwise.c" "${T3K_OGG}/src/framing.c")
target_include_directories(t3k_ogg PUBLIC "${T3K_OGG}/include" "${CMAKE_BINARY_DIR}/audio-config")
set(T3K_VORBIS_SOURCES mdct smallft block envelope window lsp lpc analysis synthesis
  psy info floor1 floor0 res0 mapping0 registry codebook sharedbook lookup bitrate vorbisenc)
set(T3K_VORBIS_FILES)
foreach(name IN LISTS T3K_VORBIS_SOURCES)
  list(APPEND T3K_VORBIS_FILES "${T3K_VORBIS}/lib/${name}.c")
endforeach()
add_library(t3k_vorbis STATIC ${T3K_VORBIS_FILES})
target_include_directories(t3k_vorbis PUBLIC "${T3K_VORBIS}/include" PRIVATE "${T3K_VORBIS}/lib")
target_link_libraries(t3k_vorbis PUBLIC t3k_ogg)
set_target_properties(t3k_ogg t3k_vorbis PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_definitions(t3k_vorbis PRIVATE _CRT_SECURE_NO_WARNINGS)
