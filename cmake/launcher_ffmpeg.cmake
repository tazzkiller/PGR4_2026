# FFmpeg for the launcher's MY RADIOS page: a song's tags, and whether the game can play it, read by the same code
# and the same libraries as the game's music player (rex/audio/song_file.h). Its own static build from the SDK's
# sources, with the launcher's static C runtime (the SDK's links the DLL one). LGPL parts only.
set(FFMPEG_DIR "${PGR4_REXGLUE_SDK_SRC}/thirdparty/FFmpeg")
set(FFMPEG_OVERLAY_SRC_DIR "${PGR4_REXGLUE_SDK_SRC}/thirdparty/ffmpeg-overlay")
include("${FFMPEG_OVERLAY_SRC_DIR}/sources.cmake")
set(pgr4_ffmpeg_lists "${CMAKE_CURRENT_BINARY_DIR}/ffmpeg_launcher")
foreach(list codec_list parser_list bsf_list)
    configure_file("${FFMPEG_OVERLAY_SRC_DIR}/${list}.c" "${pgr4_ffmpeg_lists}/libavcodec/${list}.c" COPYONLY)
endforeach()
configure_file("${FFMPEG_OVERLAY_SRC_DIR}/demuxer_list.c" "${pgr4_ffmpeg_lists}/libavformat/demuxer_list.c" COPYONLY)
configure_file("${FFMPEG_OVERLAY_SRC_DIR}/config.h.in" "${pgr4_ffmpeg_lists}/config.h" @ONLY)

add_library(pgr4_launcher_ffmpeg STATIC
    ${FFMPEG_AVUTIL_SOURCES} ${FFMPEG_AVCODEC_SOURCES} ${FFMPEG_AVFORMAT_SOURCES} ${FFMPEG_SWRESAMPLE_SOURCES}
    ${FFMPEG_MUSIC_AVCODEC_X86_SOURCES} ${FFMPEG_SWRESAMPLE_X86_SOURCES}
    # The SDK's own additions for Windows and x86-64 (thirdparty/CMakeLists.txt).
    "${FFMPEG_DIR}/libavcodec/file_open.c" "${FFMPEG_DIR}/libavformat/file_open.c"
    "${FFMPEG_DIR}/libavutil/x86/cpu.c" "${FFMPEG_DIR}/libavutil/x86/fixed_dsp_init.c"
    "${FFMPEG_DIR}/libavutil/x86/float_dsp_init.c" "${FFMPEG_DIR}/libavutil/x86/imgutils_init.c"
    "${FFMPEG_DIR}/libavutil/x86/lls_init.c"
    "${FFMPEG_DIR}/libavcodec/x86/constants.c" "${FFMPEG_DIR}/libavcodec/x86/fdctdsp_init.c"
    "${FFMPEG_DIR}/libavcodec/x86/fft_init.c" "${FFMPEG_DIR}/libavcodec/x86/idctdsp_init.c"
    "${FFMPEG_DIR}/libavcodec/x86/fdct.c" "${FFMPEG_DIR}/libavcodec/x86/mpegaudiodsp.c"
    "${FFMPEG_DIR}/libavcodec/x86/dct_init.c")
target_include_directories(pgr4_launcher_ffmpeg PRIVATE "${pgr4_ffmpeg_lists}")
target_include_directories(pgr4_launcher_ffmpeg PUBLIC "${FFMPEG_DIR}")
target_include_directories(pgr4_launcher_ffmpeg PRIVATE "${FFMPEG_DIR}/compat/atomics/win32")
target_compile_definitions(pgr4_launcher_ffmpeg PRIVATE HAVE_AV_CONFIG_H _USE_MATH_DEFINES)
target_compile_options(pgr4_launcher_ffmpeg PRIVATE -w)  # third-party code
target_link_libraries(pgr4_launcher_ffmpeg PUBLIC bcrypt)
set_target_properties(pgr4_launcher_ffmpeg PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded")
