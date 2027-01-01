#pragma once

#include <QString>

namespace platform {

/// Sets the desktop entry ID used by the window manager on Linux.
/// No-op on other platforms, where the desktop file name is not used.
void setDesktopFileName(const QString& id);

} // namespace platform
