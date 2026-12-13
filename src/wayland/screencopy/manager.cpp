#include "manager.hpp"

#include <qobject.h>

#include "build.hpp"

#if SCREENCOPY_ICC || SCREENCOPY_WLR
#include "../../core/qmlscreen.hpp"
#endif

#if SCREENCOPY_ICC
#include "image_copy_capture/image_copy_capture.hpp"
#endif

#if SCREENCOPY_WLR
#include "wlr_screencopy/wlr_screencopy.hpp"
#endif

#if SCREENCOPY_HYPRLAND_TOPLEVEL
#include "../toplevel/qml.hpp"
#include "hyprland_screencopy/hyprland_screencopy.hpp"
#endif

#if SCREENCOPY_HYPRLAND_WORKSPACE_ENABLED
#include "../hyprland/ipc/workspace.hpp"
#include "hyprland_workspace_capture/hyprland_workspace_capture.hpp"
#endif

namespace qs::wayland::screencopy {

ScreencopyContext* ScreencopyManager::createContext(QObject* object, bool paintCursors) {
	if (auto* screen = qobject_cast<QuickshellScreenInfo*>(object)) {
		if (screen->screen == nullptr) return nullptr;

#if SCREENCOPY_ICC
		{
			auto* manager = icc::IccOutputSourceManager::instance();
			if (manager->isActive()) {
				return manager->captureOutput(screen->screen, paintCursors);
			}
		}
#endif
#if SCREENCOPY_WLR
		{
			auto* manager = wlr::WlrScreencopyManager::instance();
			if (manager->isActive()) {
				return manager->captureOutput(screen->screen, paintCursors);
			}
		}
#endif
#if SCREENCOPY_HYPRLAND_TOPLEVEL
	} else if (auto* toplevel = qobject_cast<toplevel::Toplevel*>(object)) {
		auto* manager = hyprland::HyprlandScreencopyManager::instance();
		if (manager->isActive()) {
			return manager->captureToplevel(toplevel->implHandle(), paintCursors);
		}
#endif
#if SCREENCOPY_HYPRLAND_WORKSPACE_ENABLED
	} else if (auto* workspace = qobject_cast<qs::hyprland::ipc::HyprlandWorkspace*>(object)) {
		auto* manager = hyprland_workspace::HyprlandWorkspaceCaptureManager::instance();
		if (manager->isActive()) {
			return manager->captureWorkspace(workspace, paintCursors);
		}
#endif
	}

	return nullptr;
}

} // namespace qs::wayland::screencopy
