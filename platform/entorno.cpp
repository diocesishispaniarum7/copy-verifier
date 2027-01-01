#include "entorno.h"

#include <QGuiApplication>
#include <QtGlobal>

namespace platform {

void setDesktopFileName(const QString& id) {
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
    QGuiApplication::setDesktopFileName(id);
#else
    Q_UNUSED(id);
#endif
}

} // namespace platform
