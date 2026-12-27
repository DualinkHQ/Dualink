include(FetchContent)
set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(MBEDTLS_FATAL_WARNINGS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(mbedtls
    URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.8/mbedtls-3.6.8.tar.bz2
    URL_HASH SHA256=bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b
    EXCLUDE_FROM_ALL)
FetchContent_Declare(openh264
    URL https://github.com/cisco/openh264/archive/refs/tags/v2.7.0.tar.gz
    URL_HASH SHA256=5178775C8B440073E70920E97D195EFFF721C0E56D0A78CC82C919E95D54924D)
FetchContent_MakeAvailable(mbedtls openh264)
foreach(t IN ITEMS mbedcrypto mbedx509 mbedtls)
    target_compile_definitions(${t} PUBLIC MBEDTLS_ECJPAKE_C MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED)
endforeach()
set(codec "${openh264_SOURCE_DIR}/codec")
file(GLOB codec_sources CONFIGURE_DEPENDS
    "${codec}/common/src/*.cpp" "${codec}/encoder/core/src/*.cpp"
    "${codec}/encoder/plus/src/welsEncoderExt.cpp" "${codec}/processing/src/*/*.cpp"
    "${codec}/processing/src/*.cpp")
add_library(avc STATIC ${codec_sources})
target_include_directories(avc PUBLIC "${codec}/api"
    PRIVATE "${codec}/api/wels" "${codec}/common/inc" "${codec}/encoder/core/inc"
    "${codec}/encoder/plus/inc" "${codec}/processing/interface" "${codec}/processing/src/common")
target_compile_features(avc PRIVATE cxx_std_17)
install(FILES "${mbedtls_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME MbedTLS.txt)
install(FILES "${openh264_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME OpenH264.txt)

