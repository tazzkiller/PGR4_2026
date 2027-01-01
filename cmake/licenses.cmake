# licenses\THIRD-PARTY-LICENSES.txt, with the game: the libraries built into pgr4.exe, PGR4Launcher.exe and the
# SDK's DLLs, each with its own license's text as its sources have it. The parts with a license file of their
# own in licenses\ (XeGTAO, XeSS, RenoDX, Epic Online Services) are not in it.
set(pgr4_sdk_parts "${PGR4_REXGLUE_SDK_SRC}/thirdparty")
set(pgr4_licenses "THIRD-PARTY LICENSES

PGR4's PC recompilation: https://github.com/tazzkiller/PGR4_2026 (its sources and how to build it, these
libraries included, which the LGPL asks for: they can be changed and the game built again with them).
")
# name, address, what it is here, the license's file
function(pgr4_license name address note)
    set(text "")
    foreach(path ${ARGN})
        if(NOT EXISTS "${path}")
            message(WARNING "PGR4: no license file for ${name}: ${path}")
            continue()
        endif()
        file(READ "${path}" one)
        string(REPLACE "\r\n" "\n" one "${one}")
        string(APPEND text "\n${one}")
    endforeach()
    string(REPEAT "=" 100 line)
    set(pgr4_licenses "${pgr4_licenses}\n${line}\n${name}\n${address}\n${note}\n${line}\n${text}" PARENT_SCOPE)
endfunction()
set(ours "${CMAKE_CURRENT_SOURCE_DIR}/cmake/licenses")
pgr4_license("ReXGlue SDK" "https://github.com/rexglue/rexglue-sdk"
    "The recompiler and the runtime, changed: patches/rexglue-sdk.diff." "${PGR4_REXGLUE_SDK_SRC}/LICENSE")
pgr4_license("pgr4-native" "https://github.com/shaunsingh/pgr4-native" "The renderer, changed."
    "${CMAKE_CURRENT_SOURCE_DIR}/pgr4-native/LICENSE" "${CMAKE_CURRENT_SOURCE_DIR}/pgr4-native/THIRD_PARTY_NOTICES.md")
pgr4_license("PGR4-ReGPU" "https://github.com/zer0ducksgiven/PGR4-ReGPU"
    "src/pgr4_wheel_steer.cpp: how far a racing wheel turns and its linear steering. src/pgr4_hooks.cpp: the cars' projected sun shadow. pgr4-native/src/native/command_recorder.h: its method of recording the driver's calls."
    "${ours}/PGR4-ReGPU.txt")
pgr4_license("Forza Horizon 1: ReImagined" "https://github.com/FH1-ReImagined/ForzaHorizon1-ReImagined"
    "src/wheel_input.cpp, in the game and the launcher: the wheels, pedals and gear levers known by their USB numbers, by way of PGR4-ReGPU."
    "${ours}/ForzaHorizon1-ReImagined.txt")
pgr4_license("RTX40MFG-Unlock" "https://github.com/dashdogy/RTX40MFG-Unlock" "In pgr4.exe."
    "${PGR4_NATIVE_SRC}/native/mfg_unlock/LICENSE")
pgr4_license("FFmpeg" "https://github.com/wmarti/FFmpeg, commit 0604b464c7cb4ebc94940cf1f324a3b26b87717c"
    "The game's sound and the player's own radios: LGPL parts only, no GPL one." "${pgr4_sdk_parts}/FFmpeg/COPYING.LGPLv2.1")
pgr4_license("libmspack" "https://github.com/kyz/libmspack" "LGPL 2.1: the game's compressed files (lzxd.c), changed: patches/rexglue-sdk-libmspack.diff."
    "${pgr4_sdk_parts}/libmspack/libmspack/COPYING.LIB")
pgr4_license("SDL 3" "https://github.com/libsdl-org/SDL" "The controllers and the sound." "${pgr4_sdk_parts}/sdl3/LICENSE.txt")
pgr4_license("Dear ImGui" "https://github.com/ocornut/imgui" "" "${pgr4_sdk_parts}/imgui/LICENSE.txt")
pgr4_license("{fmt}" "https://github.com/fmtlib/fmt" "" "${pgr4_sdk_parts}/fmt/LICENSE")
pgr4_license("spdlog" "https://github.com/gabime/spdlog" "" "${pgr4_sdk_parts}/spdlog/LICENSE")
pgr4_license("toml++" "https://github.com/marzer/tomlplusplus" "" "${pgr4_sdk_parts}/tomlplusplus/LICENSE")
pgr4_license("SIMDe" "https://github.com/simd-everywhere/simde" "" "${pgr4_sdk_parts}/simde/COPYING")
pgr4_license("UTF8-CPP" "https://github.com/nemtrif/utfcpp" "" "${pgr4_sdk_parts}/utfcpp/LICENSE")
pgr4_license("xxHash" "https://github.com/Cyan4973/xxHash" "" "${pgr4_sdk_parts}/xxHash/LICENSE")
pgr4_license("o1heap" "https://github.com/pavel-kirienko/o1heap" "" "${pgr4_sdk_parts}/o1heap/LICENSE")
pgr4_license("AES-128" "the SDK's thirdparty/aes_128" "" "${pgr4_sdk_parts}/aes_128/LICENSE")
pgr4_license("JSON for Modern C++ 3.11.3" "https://github.com/nlohmann/json" "The launcher and the online mode."
    "${ours}/nlohmann-json.txt")
pgr4_license("stb_image" "https://github.com/nothings/stb" "Public domain." )
pgr4_license("Unicode CLDR transliteration rules" "https://www.unicode.org"
    "src/radio_latin.inc is made from them: the player's radios' titles in Latin letters." "${ours}/Unicode.txt")
pgr4_license("NVIDIA Streamline" "https://github.com/NVIDIA-RTX/Streamline" "Its DLLs (sl.*.dll) and NVIDIA's (nvngx_*.dll)."
    "${PGR4_STREAMLINE_SDK}/license.txt")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/third_party/THIRD-PARTY-LICENSES.txt" CONTENT "@pgr4_licenses@" @ONLY)
add_custom_command(TARGET pgr4 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/third_party/THIRD-PARTY-LICENSES.txt"
        "$<TARGET_FILE_DIR:pgr4>/licenses/THIRD-PARTY-LICENSES.txt")
