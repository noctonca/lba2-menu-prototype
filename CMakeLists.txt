cmake_minimum_required(VERSION 3.23)
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version" FORCE)
endif()
project(LBA2MenuProto C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 98)
if(EMSCRIPTEN)
    # em++ defaults to C++17, so CMake would leave out -std=gnu++98 and build the
    # 1997 code as C++17; as the desktop compilers, say the standard every time.
    # Targets set to C++17 add their own -std after this one, which wins.
    string(APPEND CMAKE_CXX_FLAGS " -std=gnu++98")
endif()

# lba2cc's LIB386 is built from the submodule, with its own CMake files.
# Its options are set here the way lba2cc's root CMakeLists sets them.
set(LBA2CC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lba2cc)
set(PLATFORM_BACKEND "sdl3" CACHE STRING "lba2cc platform backend")
set(SOUND_BACKEND "null" CACHE STRING "lba2cc sound backend")
set(MVIDEO_BACKEND "null" CACHE STRING "lba2cc motion video backend")
set(LBA2_BUILD_TESTS OFF)
set(ENABLE_POLY_RECORDING OFF)
set(ENABLE_ASM OFF)

if(NOT MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:-fno-strict-aliasing>)
    add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:-ffp-contract=off>)
endif()
if(APPLE)
    add_link_options(-Wl,-no_warn_duplicate_libraries)
endif()

# sdl3 on a desktop; uwp for an Xbox in Developer Mode, with lba2cc's UWP
# toolchain (tools/build-xbox.sh).
if(PLATFORM_BACKEND STREQUAL "sdl3")
    find_package(SDL3 REQUIRED CONFIG REQUIRED COMPONENTS SDL3-shared)
elseif(NOT PLATFORM_BACKEND STREQUAL "uwp")
    message(FATAL_ERROR "The prototype builds with PLATFORM_BACKEND sdl3 or uwp, not ${PLATFORM_BACKEND}")
endif()
add_subdirectory(${LBA2CC_DIR}/LIB386/PLATFORM lib386_platform)
# lba2cc's PLATFORM CMake names its headers through CMAKE_SOURCE_DIR, which is
# this repository here; point the targets at the submodule's headers.
foreach(t lba2_platform lba2_platform_entry)
    target_include_directories(${t} PUBLIC ${LBA2CC_DIR}/LIB386/H)
endforeach()
add_subdirectory(${LBA2CC_DIR}/LIB386 lib386)

# Game-layer files used as they are, straight from the submodule.
set(LBA2CC_GAME_SOURCES
    ${LBA2CC_DIR}/SOURCES/PLASMA.CPP
    ${LBA2CC_DIR}/SOURCES/FIRE.CPP
    ${LBA2CC_DIR}/SOURCES/ANIMTEX.CPP
)

# Zilla Slab Bold (SIL OFL, assets/fonts/OFL.txt) baked into the binary for the Font row.
set(EMBEDDED_FONTS_CPP)
foreach(_face Bold)
    set(_out ${CMAKE_BINARY_DIR}/embedded_font_${_face}.cpp)
    add_custom_command(
        OUTPUT ${_out}
        COMMAND ${CMAKE_COMMAND} "-DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/ZillaSlab-${_face}.ttf"
                "-DOUTPUT=${_out}" "-DSYMBOL=g_zillaSlab${_face}Ttf" -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_binary.cmake
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/ZillaSlab-${_face}.ttf ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_binary.cmake
        COMMENT "Embedding ZillaSlab-${_face}.ttf")
    list(APPEND EMBEDDED_FONTS_CPP ${_out})
endforeach()

# The LBA 2 logo traced from the intro video (assets/logo), baked in for src/video_logo.cpp.
set(EMBEDDED_LOGO_CPP ${CMAKE_BINARY_DIR}/embedded_logo.cpp)
add_custom_command(
    OUTPUT ${EMBEDDED_LOGO_CPP}
    COMMAND ${CMAKE_COMMAND} "-DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/assets/logo/lba2-logo.svg"
            "-DOUTPUT=${EMBEDDED_LOGO_CPP}" "-DSYMBOL=g_lba2LogoSvg" -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_binary.cmake
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/logo/lba2-logo.svg ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_binary.cmake
    COMMENT "Embedding lba2-logo.svg")
# The cc laid over it (assets/logo/cc.svg, written by assets/logo/make_cc.py).
set(EMBEDDED_CC_CPP ${CMAKE_BINARY_DIR}/embedded_cc.cpp)
add_custom_command(
    OUTPUT ${EMBEDDED_CC_CPP}
    COMMAND ${CMAKE_COMMAND} "-DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/assets/logo/cc.svg"
            "-DOUTPUT=${EMBEDDED_CC_CPP}" "-DSYMBOL=g_lba2CcSvg" -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_binary.cmake
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/logo/cc.svg ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_binary.cmake
    COMMENT "Embedding cc.svg")

# The menu's texts: an enum of ids and a six-language table for each of lang/menu.tsv and
# lang/help.tsv, written by CMake itself, so the build needs no Python. Headers are named and
# shaped as lba2cc's MENU_LABELS.H, so a menu file carried there compiles unchanged.
set(MENU_TEXT_DIR ${CMAKE_BINARY_DIR}/menu_text)
file(MAKE_DIRECTORY ${MENU_TEXT_DIR})
set(MENU_TEXT_CPP)
function(menu_text_table tsv header enum count row table)
    add_custom_command(
        OUTPUT ${MENU_TEXT_DIR}/${header}.H ${MENU_TEXT_DIR}/${header}.CPP
        COMMAND ${CMAKE_COMMAND} "-DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/lang/${tsv}"
                "-DOUTPUT_H=${MENU_TEXT_DIR}/${header}.H" "-DOUTPUT_CPP=${MENU_TEXT_DIR}/${header}.CPP"
                "-DHEADER=${header}.H" "-DENUM=${enum}" "-DCOUNT=${count}" "-DROW=${row}" "-DTABLE=${table}"
                -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/gen_menu_text.cmake
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/lang/${tsv} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/gen_menu_text.cmake
        COMMENT "Generating ${header} from lang/${tsv}")
    set(MENU_TEXT_CPP ${MENU_TEXT_CPP} ${MENU_TEXT_DIR}/${header}.CPP PARENT_SCOPE)
endfunction()
menu_text_table(menu.tsv MENU_LABELS MenuLocalizedLabel MENU_LABEL_COUNT MenuLabelRow LocalizedMenuLabels)
menu_text_table(help.tsv MENU_HELP MenuHelpText MENU_HELP_COUNT MenuHelpRow LocalizedMenuHelp)

add_executable(lba2menu
    src/main.cpp
    src/host.cpp
    src/game_pieces.cpp
    src/word_fire.cpp
    src/video_logo.cpp
    ${EMBEDDED_LOGO_CPP}
    ${EMBEDDED_CC_CPP}
    src/OPTIONS/OPTIONS_MENU.CPP
    src/menu_pages.cpp
    src/OPTIONS/OPTIONS_DRAW.CPP
    src/menu_look.cpp
    src/menu_state.cpp
    src/menu_settings.cpp
    src/whats_new.cpp
    src/fake_game.cpp
    src/bindings.cpp
    src/OPTIONS/OPTIONS_MORE.CPP
    src/menu_tuning.cpp
    src/ui.cpp
    src/pad_icons.cpp
    src/trace.cpp
    src/shot.cpp
    src/screen_picture.cpp
    src/screen_font.cpp
    src/prop_scale.cpp
    src/twinsun.cpp
    src/game_scene.cpp
    src/lang.cpp
    src/menu_text.cpp
    ${MENU_TEXT_CPP}
    ${EMBEDDED_FONTS_CPP}
    src/selftest.cpp
    ${LBA2CC_GAME_SOURCES}
    $<TARGET_OBJECTS:lba2_platform_entry>
)
target_include_directories(lba2menu PRIVATE
    ${MENU_TEXT_DIR}  # before lba2cc's SOURCES, which has a MENU_LABELS.H of its own
    src/OPTIONS  # the menu's files lba2cc takes, as its SOURCES/OPTIONS holds them
    src
    third_party
    ${LBA2CC_DIR}/LIB386/H
    ${LBA2CC_DIR}/SOURCES)
target_link_libraries(lba2menu PRIVATE svg sys poly 3D lba2_platform)
if(PLATFORM_BACKEND STREQUAL "sdl3")
    # SDL only for the desktop window's size and title; input goes through lba2cc's platform layer.
    target_link_libraries(lba2menu PRIVATE SDL3::SDL3)
    target_compile_definitions(lba2menu PRIVATE LBA2_PROTO_SDL=1)
else()
    # As lba2cc's SOURCES/CMakeLists.txt links its UWP exe: the C++ runtime inside,
    # the entry's wWinMain, no console, and the entry's exit wrapper.
    target_link_options(lba2menu PRIVATE -static -municode -mwindows -Wl,--wrap=exit)
endif()
set_target_properties(lba2menu PROPERTIES CXX_STANDARD 17)
# The prototype's asserts stay on in every build, the optimised one the tests run too
# (RelWithDebInfo defines NDEBUG): a bound a test walks past should stop the test.
target_compile_options(lba2menu PRIVATE -UNDEBUG)
if(EMSCRIPTEN)
    target_sources(lba2menu PRIVATE src/web.cpp)
    # The web build: the page in web/ asks for the game files and starts the menu (tools/build-web.sh).
    target_link_options(lba2menu PRIVATE
        -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 -sSTACK_SIZE=1048576
        -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=67108864
        -sFORCE_FILESYSTEM -sINVOKE_RUN=0 -sEXIT_RUNTIME
        -sEXPORTED_RUNTIME_METHODS=FS,ENV,callMain
        --shell-file ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html)
    set_target_properties(lba2menu PROPERTIES SUFFIX ".html"
        LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html)
endif()
