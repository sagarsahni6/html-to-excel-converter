// ╔══════════════════════════════════════════════════════════════════════╗
// ║  FileUtils — implementation                                        ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include "utils/FileUtils.h"

#include <QFile>
#include <QFileInfo>
#include <QStorageInfo>

namespace FileUtils {

QString formatSize(qint64 bytes)
{
    if (bytes < 0) return QStringLiteral("0 B");

    constexpr double KB = 1024.0;
    constexpr double MB = KB * 1024.0;
    constexpr double GB = MB * 1024.0;

    if (bytes >= static_cast<qint64>(GB))
        return QString::number(bytes / GB, 'f', 2) + QStringLiteral(" GB");
    if (bytes >= static_cast<qint64>(MB))
        return QString::number(bytes / MB, 'f', 1) + QStringLiteral(" MB");
    if (bytes >= static_cast<qint64>(KB))
        return QString::number(bytes / KB, 'f', 1) + QStringLiteral(" KB");

    return QString::number(bytes) + QStringLiteral(" B");
}

bool hasDiskSpace(const QString& path, qint64 requiredBytes)
{
    QStorageInfo storage(QFileInfo(path).absolutePath());
    if (!storage.isValid())
        return true;  // can't determine — assume OK
    return storage.bytesAvailable() >= requiredBytes;
}

bool safeDelete(const QString& path)
{
    if (!QFile::exists(path))
        return true;
    return QFile::remove(path);
}

QString defaultOutputPath(const QString& inputPath)
{
    QFileInfo fi(inputPath);
    return fi.absolutePath() + QStringLiteral("/")
         + fi.completeBaseName() + QStringLiteral(".xlsx");
}

QString baseName(const QString& path)
{
    return QFileInfo(path).fileName();
}

} // namespace FileUtils
