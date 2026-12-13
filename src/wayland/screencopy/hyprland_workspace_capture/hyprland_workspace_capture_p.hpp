#pragma once

#include <qtclasshelpermacros.h>
#include <qtmetamacros.h>

#include "../manager.hpp"
#include "hyprland_workspace_capture.hpp"

namespace qs::hyprland::ipc {
class HyprlandWorkspace;
}

namespace qs::wayland::workspace {
class Workspace;
}

namespace qs::wayland::screencopy::hyprland_workspace {

class HyprlandWorkspaceCaptureContext: public ScreencopyContext {
	Q_OBJECT;
public:
	HyprlandWorkspaceCaptureContext(
	    HyprlandWorkspaceCaptureManager* manager,
	    qs::hyprland::ipc::HyprlandWorkspace* workspace,
	    bool paintCursors
	);
	~HyprlandWorkspaceCaptureContext() override;
	Q_DISABLE_COPY_MOVE(HyprlandWorkspaceCaptureContext);

	void captureFrame() override;
	[[nodiscard]] buffer::WlBufferSwapchain& swapchain() override;

private slots:
	void onWorkspaceDestroyed(qs::wayland::workspace::Workspace* workspace);

private:
	void tryCreateSession();
	void onHyprlandWorkspaceDestroyed();
	void onInnerStopped();

	HyprlandWorkspaceCaptureManager* manager;
	qs::hyprland::ipc::HyprlandWorkspace* hyprlandWorkspace;
	qs::wayland::workspace::Workspace* extWorkspace = nullptr;
	ScreencopyContext* inner = nullptr;
	bool paintCursors;
	bool capturePending = false;
	bool stoppedEmitted = false;
};

} // namespace qs::wayland::screencopy::hyprland_workspace
