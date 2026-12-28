cmake_minimum_required(VERSION 3.24)
project(Veyron VERSION 0.7.2 LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
    message(FATAL_ERROR "Veyron requires Windows x64. Configure Visual Studio with -A x64.")
endif()

set(VEYRON_VISE_ABI_MAJOR 1)
set(VEYRON_VISE_ABI_MINOR 10)
set(VEYRON_GAME_BUILD "1.0.2.1")

include(FetchContent)
set(VISE_SDK_ARCHIVE
    "https://github.com/letilav0/VISE/releases/download/v0.9.10/VISE-Developer-SDK-0.9.10-windows-x64.zip"
    CACHE STRING "Release URL or absolute path to the pinned VISE Developer SDK zip")
if(IS_ABSOLUTE "${VISE_SDK_ARCHIVE}")
    file(TO_CMAKE_PATH "${VISE_SDK_ARCHIVE}" VISE_SDK_ARCHIVE)
endif()
FetchContent_Declare(vise_sdk
    URL "${VISE_SDK_ARCHIVE}"
    URL_HASH SHA256=b21330baf41f780c9061f173247020a487c589b673f0c6f771e09c299e858671
)
FetchContent_MakeAvailable(vise_sdk)
find_package(VISE 0.1.0 EXACT CONFIG REQUIRED PATHS "${vise_sdk_SOURCE_DIR}" NO_DEFAULT_PATH)

FetchContent_Declare(gta6mods
    GIT_REPOSITORY https://github.com/gta6mods-site/sdk.git
    GIT_TAG d026c503144fc685e0ebdf5bf5a5bd40dc4600af
)
FetchContent_MakeAvailable(gta6mods)

add_library(veyron_common INTERFACE)
target_include_directories(veyron_common INTERFACE src)
target_compile_features(veyron_common INTERFACE cxx_std_20)
target_compile_definitions(veyron_common INTERFACE WIN32_LEAN_AND_MEAN NOMINMAX)
if(MSVC)
    target_compile_options(veyron_common INTERFACE /W4 /permissive- /utf-8)
endif()

add_library(veyron_input STATIC
    src/input/dualsense.cpp
    src/input/flight.cpp
    src/input/menu_key.cpp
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

add_library(veyron_catalog STATIC
    src/gameplay/vehicle/catalog/search.cpp
    src/gameplay/vehicle/catalog/vehicles.cpp
)
target_link_libraries(veyron_catalog PUBLIC veyron_common)

add_library(veyron_part_names STATIC
    src/gameplay/vehicle/customize/names/parts.cpp
    src/gameplay/vehicle/customize/names/slots.cpp
)
target_link_libraries(veyron_part_names PUBLIC veyron_common)

add_library(veyron_arsenal STATIC src/gameplay/weapons/catalog/weapons.cpp)
target_link_libraries(veyron_arsenal PUBLIC veyron_common)

add_library(veyron_animations STATIC src/gameplay/player/animations/catalog/animations.cpp)
target_link_libraries(veyron_animations PUBLIC veyron_common)

add_library(veyron_places STATIC
    src/gameplay/travel/places/catalog/places.cpp
    src/gameplay/travel/places/nearest.cpp
)
target_link_libraries(veyron_places PUBLIC veyron_common)

add_library(veyron_json STATIC src/json/json.cpp)
target_link_libraries(veyron_json PUBLIC veyron_common)

add_library(veyron_update STATIC
    src/update/tracker.cpp
    src/update/updater.cpp
)
target_link_libraries(veyron_update PUBLIC veyron_common gta6mods::sdk)

add_library(veyron_ttpf STATIC src/third_party/ttpf/ttpf.cpp)
target_link_libraries(veyron_ttpf PUBLIC veyron_common)

add_library(veyron_preview STATIC
    src/preview/cache.cpp
    src/preview/canvas.cpp
    src/preview/store/locate.cpp
    src/preview/store/store.cpp
)
target_link_libraries(veyron_preview PUBLIC veyron_common vise::sdk_cpp PRIVATE veyron_ttpf)

add_library(veyron_menu STATIC
    src/menu/menu.cpp
    src/menu/model/navigator.cpp
    src/menu/overlay.cpp
    src/menu/pages/controls.cpp
    src/menu/pages/home.cpp
    src/menu/pages/pages.cpp
    src/menu/pages/player/abilities.cpp
    src/menu/pages/player/animations.cpp
    src/menu/pages/player/bodyguards.cpp
    src/menu/pages/player/money.cpp
    src/menu/pages/player/movement.cpp
    src/menu/pages/player/outfits.cpp
    src/menu/pages/player/player.cpp
    src/menu/pages/player/police.cpp
    src/menu/pages/profiles/profiles.cpp
    src/menu/pages/search.cpp
    src/menu/pages/settings.cpp
    src/menu/pages/teleport/locations.cpp
    src/menu/pages/teleport/places.cpp
    src/menu/pages/teleport/teleport.cpp
    src/menu/pages/update.cpp
    src/menu/pages/vehicle/autopilot.cpp
    src/menu/pages/vehicle/browse.cpp
    src/menu/pages/vehicle/customize/customize.cpp
    src/menu/pages/vehicle/customize/lights.cpp
    src/menu/pages/vehicle/customize/paint.cpp
    src/menu/pages/vehicle/customize/parts.cpp
    src/menu/pages/vehicle/customize/plate.cpp
    src/menu/pages/vehicle/customize/stance.cpp
    src/menu/pages/vehicle/garage.cpp
    src/menu/pages/vehicle/options.cpp
    src/menu/pages/vehicle/performance.cpp
    src/menu/pages/vehicle/saved.cpp
    src/menu/pages/vehicle/search.cpp
    src/menu/pages/vehicle/spawn.cpp
    src/menu/pages/vehicle/speedometer.cpp
    src/menu/pages/vehicle/vehicle.cpp
    src/menu/pages/weapons/arsenal.cpp
    src/menu/pages/weapons/gear.cpp
    src/menu/pages/weapons/loadouts.cpp
    src/menu/pages/weapons/weapons.cpp
    src/menu/pages/camera.cpp
    src/menu/pages/world.cpp
    src/menu/render/banner.cpp
    src/menu/render/banner_image.cpp
    src/menu/render/card.cpp
    src/menu/render/icons/path.cpp
    src/menu/render/icons/shapes.cpp
    src/menu/render/symbols.cpp
    src/menu/render/text/rasterizer.cpp
    src/menu/render/text/typesetter.cpp
    src/menu/render/tools.cpp
    src/menu/search/index.cpp
    src/menu/camera_bar/camera_bar.cpp
    src/menu/speedometer/speedometer.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/generated/fonts.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/images.cpp"
)
target_link_libraries(veyron_menu PUBLIC veyron_input veyron_animations veyron_catalog veyron_arsenal veyron_part_names veyron_places veyron_preview vise::sdk_cpp PRIVATE gdiplus d2d1 dwrite shlwapi)

add_library(veyron_game STATIC
    src/game/memory/image.cpp
    src/game/parts/parts.cpp
    src/game/plate/plates.cpp
    src/game/wheels/wheels.cpp
)
target_link_libraries(veyron_game PUBLIC veyron_common vise::sdk_cpp)

add_library(veyron_gameplay STATIC
    src/gameplay/law/heat.cpp
    src/gameplay/law/record/record.cpp
    src/gameplay/player/animations/performer.cpp
    src/gameplay/player/bodyguards/loyalty.cpp
    src/gameplay/player/bodyguards/recruiter.cpp
    src/gameplay/player/bodyguards/squad.cpp
    src/gameplay/player/character.cpp
    src/gameplay/player/health.cpp
    src/gameplay/player/money/money.cpp
    src/gameplay/player/movement/landing.cpp
    src/gameplay/player/movement/movement.cpp
    src/gameplay/player/movement/noclip.cpp
    src/gameplay/player/movement/running.cpp
    src/gameplay/player/movement/super_jump.cpp
    src/gameplay/player/outfits/collection.cpp
    src/gameplay/player/outfits/tailor.cpp
    src/gameplay/player/player.cpp
    src/gameplay/player/toggles.cpp
    src/gameplay/toggles.cpp
    src/gameplay/tools.cpp
    src/gameplay/travel/saved/spot.cpp
    src/gameplay/travel/teleport.cpp
    src/gameplay/vehicle/autopilot/autopilot.cpp
    src/gameplay/vehicle/current.cpp
    src/gameplay/vehicle/customize/appearance.cpp
    src/gameplay/vehicle/customize/lights.cpp
    src/gameplay/vehicle/customize/paint/book.cpp
    src/gameplay/vehicle/customize/paint/painter.cpp
    src/gameplay/vehicle/customize/plate/plate.cpp
    src/gameplay/vehicle/customize/stance/stance.cpp
    src/gameplay/vehicle/customize/workshop/fitter.cpp
    src/gameplay/vehicle/customize/workshop/workshop.cpp
    src/gameplay/vehicle/garage/saved/valet.cpp
    src/gameplay/vehicle/last/last_car.cpp
    src/gameplay/vehicle/repair.cpp
    src/gameplay/vehicle/spawn/spawner.cpp
    src/gameplay/vehicle/speed/speed.cpp
    src/gameplay/vehicle/tuning/nitrous.cpp
    src/gameplay/vehicle/tuning/tuning.cpp
    src/gameplay/weapons/ammo.cpp
    src/gameplay/weapons/armory.cpp
    src/gameplay/weapons/weapons.cpp
    src/gameplay/camera/flight.cpp
    src/gameplay/camera/free_camera.cpp
    src/gameplay/world/effects.cpp
    src/gameplay/world/map/reveal.cpp
    src/gameplay/world/weather.cpp
)
target_link_libraries(veyron_gameplay PUBLIC veyron_game veyron_catalog veyron_arsenal veyron_part_names veyron_places vise::sdk_cpp)

add_library(veyron_settings STATIC
    src/settings/file.cpp
    src/settings/garage/car_file.cpp
    src/settings/garage/garage.cpp
    src/settings/locations/atlas.cpp
    src/settings/locations/location_file.cpp
    src/settings/named_files.cpp
    src/settings/names.cpp
    src/settings/outfits/closet.cpp
    src/settings/outfits/outfit_file.cpp
    src/settings/preferences.cpp
    src/settings/profiles/library.cpp
    src/settings/profiles/profile.cpp
)
target_link_libraries(veyron_settings PUBLIC veyron_input veyron_catalog veyron_arsenal veyron_places veyron_json vise::sdk_cpp)

add_library(veyron_core OBJECT src/vise/bodyguards.cpp src/vise/garage.cpp src/vise/locations.cpp src/vise/outfits.cpp src/vise/plugin.cpp src/vise/profiles.cpp)
target_link_libraries(veyron_core PUBLIC veyron_menu veyron_gameplay veyron_settings veyron_update)
target_compile_definitions(veyron_core PRIVATE VEYRON_VERSION="${PROJECT_VERSION}"
    VEYRON_VISE_ABI_MAJOR=${VEYRON_VISE_ABI_MAJOR} VEYRON_VISE_ABI_MINOR=${VEYRON_VISE_ABI_MINOR}
    VEYRON_VISE_ABI="${VEYRON_VISE_ABI_MAJOR}.${VEYRON_VISE_ABI_MINOR}" VEYRON_GAME_BUILD="${VEYRON_GAME_BUILD}")

add_library(veyron_windows STATIC
    src/input/windows/dualsense_reader.cpp
    src/input/windows/gamepad.cpp
    src/platform/clipboard.cpp
    src/platform/explorer.cpp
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

    add_executable(player_tests tests/gameplay/player.cpp)
    target_link_libraries(player_tests PRIVATE veyron_gameplay)
    add_test(NAME player COMMAND player_tests)

    add_executable(effects_tests tests/gameplay/effects.cpp)
    target_link_libraries(effects_tests PRIVATE veyron_gameplay)
    add_test(NAME effects COMMAND effects_tests)

    add_executable(teleport_tests tests/gameplay/teleport.cpp)
    target_link_libraries(teleport_tests PRIVATE veyron_gameplay)
    add_test(NAME teleport COMMAND teleport_tests)

    add_executable(places_tests tests/gameplay/travel/places.cpp)
    target_link_libraries(places_tests PRIVATE veyron_places)
    add_test(NAME places COMMAND places_tests)

    add_executable(record_tests tests/gameplay/law/record.cpp)
    target_link_libraries(record_tests PRIVATE veyron_gameplay)
    add_test(NAME record COMMAND record_tests)

    add_executable(speed_tests tests/gameplay/vehicle/speed.cpp)
    target_link_libraries(speed_tests PRIVATE veyron_gameplay)
    add_test(NAME speed COMMAND speed_tests)

    add_executable(heat_tests tests/gameplay/heat.cpp)
    target_link_libraries(heat_tests PRIVATE veyron_gameplay)
    add_test(NAME heat COMMAND heat_tests)

    add_executable(flight_tests tests/input/flight.cpp)
    target_link_libraries(flight_tests PRIVATE veyron_input)
    add_test(NAME flight COMMAND flight_tests)

    add_executable(dualsense_tests tests/input/dualsense.cpp)
    target_link_libraries(dualsense_tests PRIVATE veyron_input)
    add_test(NAME dualsense COMMAND dualsense_tests)

    add_executable(catalog_tests tests/gameplay/vehicle/catalog.cpp)
    target_link_libraries(catalog_tests PRIVATE veyron_settings)
    add_test(NAME catalog COMMAND catalog_tests)

    add_executable(spawn_tests tests/gameplay/vehicle/spawn.cpp)
    target_link_libraries(spawn_tests PRIVATE veyron_gameplay)
    add_test(NAME spawn COMMAND spawn_tests)

    add_executable(driving_tests tests/gameplay/vehicle/driving.cpp)
    target_link_libraries(driving_tests PRIVATE veyron_gameplay)
    add_test(NAME driving COMMAND driving_tests)

    add_executable(last_car_tests tests/gameplay/vehicle/last_car.cpp)
    target_link_libraries(last_car_tests PRIVATE veyron_gameplay)
    add_test(NAME last_car COMMAND last_car_tests)

    add_executable(customize_tests tests/gameplay/vehicle/customize.cpp)
    target_link_libraries(customize_tests PRIVATE veyron_gameplay)
    add_test(NAME customize COMMAND customize_tests)

    add_executable(plate_tests tests/gameplay/vehicle/plates.cpp)
    target_link_libraries(plate_tests PRIVATE veyron_gameplay)
    add_test(NAME plates COMMAND plate_tests)

    add_executable(camera_tests tests/gameplay/camera.cpp)
    target_link_libraries(camera_tests PRIVATE veyron_gameplay)
    add_test(NAME camera COMMAND camera_tests)

    add_executable(workshop_tests tests/gameplay/vehicle/workshop.cpp)
    target_link_libraries(workshop_tests PRIVATE veyron_gameplay)
    add_test(NAME workshop COMMAND workshop_tests)

    add_executable(stance_tests tests/gameplay/vehicle/stance.cpp)
    target_link_libraries(stance_tests PRIVATE veyron_gameplay)
    add_test(NAME stance COMMAND stance_tests)

    add_executable(animation_tests tests/gameplay/animations.cpp)
    target_link_libraries(animation_tests PRIVATE veyron_gameplay veyron_animations)
    add_test(NAME animations COMMAND animation_tests)

    add_executable(outfit_tests tests/gameplay/outfits.cpp)
    target_link_libraries(outfit_tests PRIVATE veyron_gameplay)
    add_test(NAME outfits COMMAND outfit_tests)

    add_executable(bodyguard_tests tests/gameplay/bodyguards.cpp)
    target_link_libraries(bodyguard_tests PRIVATE veyron_gameplay)
    add_test(NAME bodyguards COMMAND bodyguard_tests)

    add_executable(noclip_tests tests/gameplay/noclip.cpp)
    target_link_libraries(noclip_tests PRIVATE veyron_gameplay)
    add_test(NAME noclip COMMAND noclip_tests)

    add_executable(armory_tests tests/gameplay/weapons/armory.cpp)
    target_link_libraries(armory_tests PRIVATE veyron_gameplay)
    add_test(NAME armory COMMAND armory_tests)

    add_executable(profile_tests tests/settings/profiles.cpp)
    target_link_libraries(profile_tests PRIVATE veyron_settings)
    add_test(NAME profiles COMMAND profile_tests)

    add_executable(garage_tests tests/settings/garage.cpp)
    target_link_libraries(garage_tests PRIVATE veyron_settings)
    add_test(NAME garage COMMAND garage_tests)

    add_executable(closet_tests tests/settings/outfits.cpp)
    target_link_libraries(closet_tests PRIVATE veyron_settings)
    add_test(NAME closet COMMAND closet_tests)

    add_executable(location_tests tests/settings/locations.cpp)
    target_link_libraries(location_tests PRIVATE veyron_settings)
    add_test(NAME locations COMMAND location_tests)

    add_executable(navigation_tests tests/menu/navigation.cpp)
    target_link_libraries(navigation_tests PRIVATE veyron_menu)
    add_test(NAME navigation COMMAND navigation_tests)

    add_executable(preview_tests tests/preview/cache.cpp)
    target_link_libraries(preview_tests PRIVATE veyron_preview veyron_catalog)
    add_test(NAME preview COMMAND preview_tests)

    add_executable(update_tests tests/update/update.cpp)
    target_link_libraries(update_tests PRIVATE veyron_update)
    add_test(NAME update COMMAND update_tests)

    add_executable(update_live EXCLUDE_FROM_ALL tests/update/live.cpp)
    target_link_libraries(update_live PRIVATE veyron_update)

    add_library(veyron_screens STATIC tests/menu/screens/screen.cpp)
    target_link_libraries(veyron_screens PUBLIC veyron_menu gdiplus)

    add_executable(layout_tests tests/menu/layout.cpp)
    target_link_libraries(layout_tests PRIVATE veyron_screens)
    add_test(NAME layout COMMAND layout_tests)

    add_executable(hud_tests tests/menu/hud.cpp)
    target_link_libraries(hud_tests PRIVATE veyron_screens)
    add_test(NAME hud COMMAND hud_tests)

    add_executable(menu_gallery tests/menu/gallery.cpp)
    target_link_libraries(menu_gallery PRIVATE veyron_screens)
    target_compile_definitions(menu_gallery PRIVATE VEYRON_VERSION="${PROJECT_VERSION}")
    add_test(NAME menu_gallery COMMAND menu_gallery)

    add_executable(dualsense_device EXCLUDE_FROM_ALL tests/hardware/dualsense_device.cpp)
    target_link_libraries(dualsense_device PRIVATE veyron_windows)
endif()
