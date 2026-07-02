cmake_minimum_required(VERSION 4.2)
project(IvyWidgets C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_definitions(-D_GNU_SOURCE -DIVY_DEBUG)

find_package(PkgConfig REQUIRED)

pkg_check_modules(WAYLAND_CLIENT    REQUIRED wayland-client)
pkg_check_modules(WAYLAND_CURSOR    REQUIRED wayland-cursor)
pkg_check_modules(WAYLAND_EGL       REQUIRED wayland-egl)
pkg_check_modules(EGL               REQUIRED egl)
pkg_check_modules(GLESv2            REQUIRED glesv2)
pkg_check_modules(WAYLAND_PROTOCOLS REQUIRED wayland-protocols)
pkg_check_modules(WLR_PROTOCOLS     REQUIRED wlr-protocols)

pkg_get_variable(WAYLAND_PROTOCOLS_DIR wayland-protocols pkgdatadir)
pkg_get_variable(WLR_PROTOCOLS_DIR wlr-protocols pkgdatadir)

find_program(WAYLAND_SCANNER NAMES wayland-scanner REQUIRED)

set(WLR_LAYER_SHELL_XML "${WLR_PROTOCOLS_DIR}/unstable/wlr-layer-shell-unstable-v1.xml")
set(WLR_LAYER_SHELL_HEADER "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-unstable-v1-client-protocol.h")
set(WLR_LAYER_SHELL_CODE   "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-unstable-v1-client-protocol.c")

add_custom_command(
        OUTPUT  "${WLR_LAYER_SHELL_HEADER}"
        COMMAND ${WAYLAND_SCANNER} client-header ${WLR_LAYER_SHELL_XML} ${WLR_LAYER_SHELL_HEADER}
        DEPENDS ${WLR_LAYER_SHELL_XML}
        COMMENT "Generating wlr-layer-shell client header..."
)
add_custom_command(
        OUTPUT  "${WLR_LAYER_SHELL_CODE}"
        COMMAND ${WAYLAND_SCANNER} private-code ${WLR_LAYER_SHELL_XML} ${WLR_LAYER_SHELL_CODE}
        DEPENDS ${WLR_LAYER_SHELL_XML}
        COMMENT "Generating wlr-layer-shell private code..."
)

set(XDG_SHELL_XML    "${WAYLAND_PROTOCOLS_DIR}/stable/xdg-shell/xdg-shell.xml")
set(XDG_SHELL_CODE   "${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-client-protocol.c")
set(XDG_SHELL_HEADER "${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-client-protocol.h")

add_custom_command(
        OUTPUT  "${XDG_SHELL_HEADER}"
        COMMAND ${WAYLAND_SCANNER} client-header ${XDG_SHELL_XML} ${XDG_SHELL_HEADER}
        DEPENDS ${XDG_SHELL_XML}
        COMMENT "Generating xdg-shell client header..."
)
add_custom_command(
        OUTPUT  "${XDG_SHELL_CODE}"
        COMMAND ${WAYLAND_SCANNER} private-code ${XDG_SHELL_XML} ${XDG_SHELL_CODE}
        DEPENDS ${XDG_SHELL_XML}
        COMMENT "Generating xdg-shell private code..."
)

add_executable(${PROJECT_NAME}
        src/main.c
        src/egl.c
        src/theme.c
        src/arena/linear.c

        src/batcher/quad.c
        src/batcher/text.c
        src/layout/layout.c

        src/wayland/core.c
        src/wayland/listener.c
        src/wayland/renderer.c

        src/component/button.c

        src/widgets/bar.c
        src/widgets/sidebar.c

        ${WLR_LAYER_SHELL_HEADER}
        ${WLR_LAYER_SHELL_CODE}
        ${XDG_SHELL_HEADER}
        ${XDG_SHELL_CODE}
)

target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_BINARY_DIR}
        ${WAYLAND_CLIENT_INCLUDE_DIRS}
        ${WAYLAND_CURSOR_INCLUDE_DIRS}
        ${WAYLAND_EGL_INCLUDE_DIRS}
        ${EGL_INCLUDE_DIRS}
        ${GLESv2_INCLUDE_DIRS}
        include
)

target_link_libraries(${PROJECT_NAME} PRIVATE
        ${WAYLAND_CLIENT_LIBRARIES}
        ${WAYLAND_CURSOR_LIBRARIES}
        ${WAYLAND_EGL_LIBRARIES}
        ${EGL_LIBRARIES}
        ${GLESv2_LIBRARIES}
)