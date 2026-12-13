qt_add_library(quickshell-wayland-screencopy-hyprland-workspace STATIC
	hyprland_workspace_capture.cpp
)

wl_proto(wlp-hyprland-workspace-image-capture-source hyprland-workspace-image-capture-source-v1 "${CMAKE_CURRENT_SOURCE_DIR}")

# The generated client header uses ext_image_capture_source_v1_interface without declaring it.
foreach(_tgt wlp-hyprland-workspace-image-capture-source wl-proto-hyprland-workspace-image-capture-source-v1-wl)
	target_link_libraries(${_tgt} wlp-image-capture-source) # plain signature: wl_proto already links the qwayland target plainly
	target_compile_options(${_tgt} PRIVATE -include wayland-ext-image-capture-source-v1-client-protocol.h)
endforeach()

target_link_libraries(quickshell-wayland-screencopy-hyprland-workspace PRIVATE
	Qt::WaylandClient Qt::WaylandClientPrivate wayland-client
	Qt::Quick # for pch
	quickshell-wayland-windowsystem # WorkspaceManager symbols (ext_workspace.cpp)
	quickshell-hyprland-ipc # HyprlandWorkspace metaobject/nameChanged symbols (ipc/workspace.cpp)
)

target_link_libraries(quickshell-wayland-screencopy-hyprland-workspace PUBLIC
	wlp-hyprland-workspace-image-capture-source
	quickshell-wayland-screencopy-icc
	wlp-ext-workspace # for ext_workspace.hpp, defined in windowmanager
	wlp-foreign-toplevel # for hyprland/ipc/workspace.hpp -> wlr_toplevel.hpp
)

qs_pch(quickshell-wayland-screencopy-hyprland-workspace SET large)
