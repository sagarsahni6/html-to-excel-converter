#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  FileUtils — file system helpers                                   ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QString>

namespace FileUtils {

/// Format a byte count as a human-readable string (e.g. "247.3 MB").
QString formatSize(qint64 bytes);

/// Check if there is at least `requiredBytes` of free disk space at `path`.
bool hasDiskSpace(const QString& path, qint64 requiredBytes);

/// Safely delete a file if it exists.  Returns true on success or if
/// the file didn't exist.
bool safeDelete(const QString& path);

/// Generate a default output path: "foo.html" → "foo.xlsx".
QString defaultOutputPath(const QString& inputPath);

/// Get just the filename from a full path.
QString baseName(const QString& path);

} // namespace FileUtils
