#include "hyprland_workspace_capture.hpp"

#include <qlogging.h>
#include <qloggingcategory.h>
#include <qobject.h>
#include <qtmetamacros.h>
#include <qwaylandclientextension.h>

#include "../../../core/logcat.hpp"
#include "../../windowmanager/ext_workspace.hpp"
#include "../../hyprland/ipc/workspace.hpp"
#include "../image_copy_capture/image_copy_capture.hpp"
#include "../manager.hpp"
#include "hyprland_workspace_capture_p.hpp"

namespace qs::wayland::screencopy::hyprland_workspace {

namespace {
QS_LOGGING_CATEGORY(logWorkspaceCapture, "quickshell.wayland.screencopy.hyprland_workspace", QtWarningMsg);
}

HyprlandWorkspaceCaptureManager::HyprlandWorkspaceCaptureManager()
    : QWaylandClientExtensionTemplate(1) {
	this->initialize();
}

HyprlandWorkspaceCaptureManager* HyprlandWorkspaceCaptureManager::instance() {
	static auto* instance = new HyprlandWorkspaceCaptureManager();
	return instance;
}

ScreencopyContext* HyprlandWorkspaceCaptureManager::captureWorkspace(
    qs::hyprland::ipc::HyprlandWorkspace* workspace,
    bool paintCursors
) {
	return new HyprlandWorkspaceCaptureContext(this, workspace, paintCursors);
}

HyprlandWorkspaceCaptureContext::HyprlandWorkspaceCaptureContext(
    HyprlandWorkspaceCaptureManager* manager,
    qs::hyprland::ipc::HyprlandWorkspace* workspace,
    bool paintCursors
)
    : manager(manager)
    , hyprlandWorkspace(workspace)
    , paintCursors(paintCursors) {
	// Instantiating the singleton binds ext-workspace-v1 even if the
	// windowmanager module was never touched by QML.
	auto* workspaceManager = wayland::workspace::WorkspaceManager::instance();

	QObject::connect(
	    workspaceManager,
	    &wayland::workspace::WorkspaceManager::workspaceDestroyed,
	    this,
	    &HyprlandWorkspaceCaptureContext::onWorkspaceDestroyed
	);

	// IPC and Wayland events for a new workspace can arrive in either order,
	// and names can change, so retry resolution on any of these.
	QObject::connect(
	    workspaceManager,
	    &wayland::workspace::WorkspaceManager::workspaceCreated,
	    this,
	    [this](wayland::workspace::Workspace* /*unused*/) { this->tryCreateSession(); }
	);
	QObject::connect(
	    workspaceManager,
	    &wayland::workspace::WorkspaceManager::serverCommit,
	    this,
	    [this]() { this->tryCreateSession(); }
	);
	QObject::connect(
	    this->hyprlandWorkspace,
	    &qs::hyprland::ipc::HyprlandWorkspace::nameChanged,
	    this,
	    [this]() { this->tryCreateSession(); }
	);
	QObject::connect(
	    this->hyprlandWorkspace,
	    &QObject::destroyed,
	    this,
	    &HyprlandWorkspaceCaptureContext::onHyprlandWorkspaceDestroyed
	);

	this->tryCreateSession();
}

// inner is parented to this; QObject's destructor deletes it.
HyprlandWorkspaceCaptureContext::~HyprlandWorkspaceCaptureContext() {}

void HyprlandWorkspaceCaptureContext::captureFrame() {
	if (this->inner) {
		this->inner->captureFrame();
	} else if (!this->stoppedEmitted) {
		this->capturePending = true;
	}
}

buffer::WlBufferSwapchain& HyprlandWorkspaceCaptureContext::swapchain() {
	return this->inner ? this->inner->swapchain() : this->mSwapchain;
}

void HyprlandWorkspaceCaptureContext::tryCreateSession() {
	if (this->inner || this->stoppedEmitted || !this->hyprlandWorkspace) return;
	if (!this->manager->isActive() || !icc::IccManager::instance()->isActive()) return;

	// Hyprland sends displayName() as the ext-workspace name and as the IPC
	// "name" field, so the two match for numbered, named, and special
	// workspaces alike (coordinates only exist when every workspace in the group is numbered).
	auto name = this->hyprlandWorkspace->bindableName().value();
	if (name.isEmpty()) return; // empty names on either side would false-match an unrelated workspace
	wayland::workspace::Workspace* extWorkspace = nullptr;

	for (auto* workspace: wayland::workspace::WorkspaceManager::instance()->workspaces()) {
		if (workspace && workspace->object() && workspace->name == name) {
			extWorkspace = workspace;
			break;
		}
	}

	if (!extWorkspace) return;

	this->extWorkspace = extWorkspace;

	// windows_only (0): layer-shell surfaces are excluded by design; the
	// shell composites its own surfaces over the capture.
	auto* source = this->manager->create_source(
	    extWorkspace->object(),
	    QtWayland::hyprland_workspace_image_capture_source_manager_v1::capture_mode_windows_only
	);
	if (!source) return;

	this->inner = icc::IccManager::instance()->createSession(source, this->paintCursors);
	this->inner->setParent(this);

	QObject::connect(
	    this->inner,
	    &ScreencopyContext::frameCaptured,
	    this,
	    &ScreencopyContext::frameCaptured
	);
	QObject::connect(
	    this->inner,
	    &ScreencopyContext::stopped,
	    this,
	    &HyprlandWorkspaceCaptureContext::onInnerStopped
	);

	if (this->capturePending) {
		this->capturePending = false;
		this->inner->captureFrame();
	}
}

void HyprlandWorkspaceCaptureContext::onWorkspaceDestroyed(qs::wayland::workspace::Workspace* workspace) {
	if (workspace != this->extWorkspace) return;

	// The compositor would keep producing transparent frames from the
	// orphaned source; stop instead. The ext Workspace object is deleted
	// after this signal (deferred to done), but its handle is already gone,
	// and we never touch it again.
	qCWarning(logWorkspaceCapture) << "Workspace destroyed while recording. Stopping" << this;
	this->extWorkspace = nullptr;
	this->stoppedEmitted = true;
	emit this->stopped();
}

void HyprlandWorkspaceCaptureContext::onHyprlandWorkspaceDestroyed() {
	this->hyprlandWorkspace = nullptr;
	if (this->stoppedEmitted) return;
	this->stoppedEmitted = true;
	emit this->stopped();
}

void HyprlandWorkspaceCaptureContext::onInnerStopped() {
	if (this->stoppedEmitted) return;
	this->stoppedEmitted = true;
	emit this->stopped();
}

} // namespace qs::wayland::screencopy::hyprland_workspace
