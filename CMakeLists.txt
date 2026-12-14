cmake_minimum_required(VERSION 3.20)

project(feather LANGUAGES CXX)

include(GNUInstallDirs)

option(ENABLE_ASAN  "Enable AddressSanitizer"           FALSE)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" FALSE)
option(XWAYLAND     "Enable XWayland support"           TRUE)

set(CMAKE_CXX_STANDARD          23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS        OFF)

find_package(PkgConfig REQUIRED)

pkg_check_modules(WLROOTS           REQUIRED IMPORTED_TARGET wlroots-0.20)
pkg_check_modules(WAYLAND_SERVER    REQUIRED IMPORTED_TARGET wayland-server)
pkg_check_modules(XKBCOMMON         REQUIRED IMPORTED_TARGET xkbcommon) 
pkg_check_modules(LUA               REQUIRED IMPORTED_TARGET lua5.5)
pkg_check_modules(EGL               REQUIRED IMPORTED_TARGET egl)
pkg_check_modules(GLES2             REQUIRED IMPORTED_TARGET glesv2)
pkg_check_modules(LIBDRM            REQUIRED IMPORTED_TARGET libdrm)

pkg_check_modules(WAYLAND_PROTOCOLS REQUIRED wayland-protocols)

if(XWAYLAND)
    # these aren't currently used but will be
    pkg_check_modules(XCB           REQUIRED IMPORTED_TARGET xcb)
    pkg_check_modules(XCB_ICCCM     REQUIRED IMPORTED_TARGET xcb-icccm)
endif()

pkg_get_variable(WAYLAND_PROTOCOLS_PKGDATADIR
    wayland-protocols
    pkgdatadir
)

find_program(WAYLAND_SCANNER
    NAMES wayland-scanner
    REQUIRED
)

set(PROTOCOL_DIR "${CMAKE_CURRENT_BINARY_DIR}/protocols")
set(XDG_XML      "${WAYLAND_PROTOCOLS_PKGDATADIR}/stable/xdg-shell/xdg-shell.xml")

set(XDG_HEADER   "${PROTOCOL_DIR}/xdg-shell-protocol.h")
set(XDG_CODE     "${PROTOCOL_DIR}/xdg-shell-protocol.c")

add_custom_command(
    OUTPUT "${XDG_HEADER}" "${XDG_CODE}"

    COMMAND ${CMAKE_COMMAND} -E make_directory "${PROTOCOL_DIR}"

    COMMAND "${WAYLAND_SCANNER}" server-header "${XDG_XML}" "${XDG_HEADER}"
    COMMAND "${WAYLAND_SCANNER}" private-code "${XDG_XML}" "${XDG_CODE}"

    DEPENDS "${XDG_XML}"

    COMMENT "Generating xdg-shell protocol"
    VERBATIM
)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_executable(feather
    ${SOURCES}
    "${XDG_CODE}"
    "${XDG_HEADER}"
)

target_include_directories(feather PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/debug"
    "${PROTOCOL_DIR}"
)

target_compile_definitions(feather PRIVATE WLR_USE_UNSTABLE)

if(XWAYLAND)
    target_compile_definitions(feather PRIVATE XWAYLAND)
endif()

if(ENABLE_ASAN)
    target_compile_options(feather PRIVATE
        -fsanitize=address
        -fno-omit-frame-pointer
    )

    target_link_options(feather PRIVATE -fsanitize=address)
endif()

if(ENABLE_UBSAN)
    target_compile_options(feather PRIVATE
        -fsanitize=undefined
        -fno-omit-frame-pointer
    )

    target_link_options(feather PRIVATE -fsanitize=undefined)
endif()

target_link_libraries(feather PRIVATE
    PkgConfig::WLROOTS
    PkgConfig::WAYLAND_SERVER
    PkgConfig::XKBCOMMON
    PkgConfig::LUA
    PkgConfig::EGL
    PkgConfig::GLES2
    PkgConfig::LIBDRM
)

if(XWAYLAND)
    target_link_libraries(feather PRIVATE PkgConfig::XCB PkgConfig::XCB_ICCCM)
else()
    message(STATUS "Building without XWayland support!")
endif()

install(TARGETS feather RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/examples/feather.desktop" DESTINATION share/wayland-sessions)