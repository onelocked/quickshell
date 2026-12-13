#pragma once

#include <wayland-ext-image-capture-source-v1-client-protocol.h> // declares ext_image_capture_source_v1_interface, referenced by the qwayland header below
#include <qwayland-hyprland-workspace-image-capture-source-v1.h>
#include <qwaylandclientextension.h>

#include "../manager.hpp"

namespace qs::hyprland::ipc {
class HyprlandWorkspace;
}

namespace qs::wayland::workspace {
class Workspace;
}

namespace qs::wayland::screencopy::hyprland_workspace {

class HyprlandWorkspaceCaptureManager
    : public QWaylandClientExtensionTemplate<HyprlandWorkspaceCaptureManager>
    , public QtWayland::hyprland_workspace_image_capture_source_manager_v1 {
public:
	ScreencopyContext* captureWorkspace(qs::hyprland::ipc::HyprlandWorkspace* workspace, bool paintCursors);

	static HyprlandWorkspaceCaptureManager* instance();

private:
	explicit HyprlandWorkspaceCaptureManager();
};

} // namespace qs::wayland::screencopy::hyprland_workspace
