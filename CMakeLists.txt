cmake_minimum_required(VERSION 3.24)
project(Veyron VERSION 0.4.2 LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
    message(FATAL_ERROR "Veyron requires Windows x64. Configure Visual Studio with -A x64.")
endif()

include(FetchContent)
set(VISE_SDK_ARCHIVE
    "https://github.com/letilav0/VISE/releases/download/v0.9.1/VISE-Developer-SDK-0.9.1-windows-x64.zip"
    CACHE STRING "Release URL or absolute path to the VISE v0.9.1 SDK zip")
if(IS_ABSOLUTE "${VISE_SDK_ARCHIVE}")
    file(TO_CMAKE_PATH "${VISE_SDK_ARCHIVE}" VISE_SDK_ARCHIVE)
endif()
FetchContent_Declare(vise_sdk
    URL "${VISE_SDK_ARCHIVE}"
    URL_HASH SHA256=5412384cb9d5873837d8aa7b6e533c3eb73e2d8c6ee9ea43adc5b8ba2566965a
)
FetchContent_MakeAvailable(vise_sdk)
find_package(VISE 0.1.0 EXACT CONFIG REQUIRED PATHS "${vise_sdk_SOURCE_DIR}" NO_DEFAULT_PATH)

add_library(veyron_common INTERFACE)
target_include_directories(veyron_common INTERFACE src)
target_compile_features(veyron_common INTERFACE cxx_std_20)
target_compile_definitions(veyron_common INTERFACE WIN32_LEAN_AND_MEAN NOMINMAX)
if(MSVC)
    target_compile_options(veyron_common INTERFACE /W4 /permissive-)
endif()

add_library(veyron_input STATIC
    src/input/dualsense.cpp
    src/input/navigation.cpp
)
target_link_libraries(veyron_input PUBLIC veyron_common)

include(cmake/embed.cmake)
veyron_embed("${CMAKE_CURRENT_BINARY_DIR}/generated/fonts.cpp" "menu/render/text/fonts.hpp" "veyron::ui::fonts"
    "oswald=${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/oswald/oswald-latin-wght-normal.woff2"
    "outfit=${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/outfit/outfit-latin-wght-normal.woff2"
)
veyron_embed("${CMAKE_CURRENT_BINARY_DIR}/generated/images.cpp" "menu/render/images.hpp" "veyron::ui::images"
    "banner=${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/banner-header.jpg"
)

add_library(veyron_menu STATIC
    src/menu/menu.cpp
    src/menu/overlay.cpp
    src/menu/render/banner.cpp
    src/menu/render/banner_image.cpp
    src/menu/render/symbols.cpp
    src/menu/render/text/rasterizer.cpp
    src/menu/render/text/typesetter.cpp
    src/menu/render/tools.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/generated/fonts.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/images.cpp"
)
target_link_libraries(veyron_menu PUBLIC veyron_input vise::sdk_cpp PRIVATE gdiplus d2d1 dwrite shlwapi)

add_library(veyron_gameplay STATIC
    src/gameplay/law/heat.cpp
    src/gameplay/toggles.cpp
    src/gameplay/tools.cpp
    src/gameplay/travel/teleport.cpp
)
target_link_libraries(veyron_gameplay PUBLIC veyron_common vise::sdk_cpp)

add_library(veyron_core OBJECT
    src/settings/preferences.cpp
    src/vise/plugin.cpp
)
target_link_libraries(veyron_core PUBLIC veyron_menu veyron_gameplay)
target_compile_definitions(veyron_core PRIVATE VEYRON_VERSION="${PROJECT_VERSION}")

add_library(veyron_windows STATIC
    src/input/windows/dualsense_reader.cpp
    src/input/windows/gamepad.cpp
    src/platform/windows.cpp
)
target_link_libraries(veyron_windows PUBLIC veyron_input PRIVATE user32 xinput9_1_0)

add_library(Veyron MODULE src/vise/buttons.cpp)
target_link_libraries(Veyron PRIVATE veyron_core veyron_windows)
set_target_properties(Veyron PROPERTIES PREFIX "" SUFFIX ".asi")

include(CTest)
if(BUILD_TESTING)
    add_test(NAME sdk_host COMMAND "${vise_sdk_SOURCE_DIR}/bin/vise-sdk-host.exe" "$<TARGET_FILE:Veyron>")
    set_tests_properties(sdk_host PROPERTIES PASS_REGULAR_EXPRESSION
        "Veyron: offline host.*Veyron: offline tick received.*Veyron: shutdown.*VISE SDK host finished")

    add_executable(callback_tests tests/integration/callbacks.cpp)
    target_link_libraries(callback_tests PRIVATE veyron_core)
    add_test(NAME callbacks COMMAND callback_tests)

    add_executable(gameplay_tests tests/gameplay/tools.cpp)
    target_link_libraries(gameplay_tests PRIVATE veyron_gameplay)
    add_test(NAME gameplay COMMAND gameplay_tests)

    add_executable(toggle_tests tests/gameplay/toggles.cpp)
    target_link_libraries(toggle_tests PRIVATE veyron_gameplay)
    add_test(NAME toggles COMMAND toggle_tests)

    add_executable(teleport_tests tests/gameplay/teleport.cpp)
    target_link_libraries(teleport_tests PRIVATE veyron_gameplay)
    add_test(NAME teleport COMMAND teleport_tests)

    add_executable(heat_tests tests/gameplay/heat.cpp)
    target_link_libraries(heat_tests PRIVATE veyron_gameplay)
    add_test(NAME heat COMMAND heat_tests)

    add_executable(dualsense_tests tests/input/dualsense.cpp)
    target_link_libraries(dualsense_tests PRIVATE veyron_input)
    add_test(NAME dualsense COMMAND dualsense_tests)

    add_executable(layout_tests tests/menu/layout.cpp)
    target_link_libraries(layout_tests PRIVATE veyron_menu gdiplus)
    add_test(NAME layout COMMAND layout_tests)

    add_executable(dualsense_device EXCLUDE_FROM_ALL tests/hardware/dualsense_device.cpp)
    target_link_libraries(dualsense_device PRIVATE veyron_windows)
endif()
