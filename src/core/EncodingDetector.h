#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  EncodingDetector — BOM + meta charset + heuristic fallback        ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QString>

class EncodingDetector {
public:
    /// Detect the character encoding of the given file.
    ///
    /// Strategy (in order):
    ///   1. Check for a Byte Order Mark (UTF-8, UTF-16 LE/BE, UTF-32 LE/BE)
    ///   2. Scan the first 4 KB for <meta charset="..."> or
    ///      <meta http-equiv="Content-Type" content="...; charset=...">
    ///   3. Attempt a UTF-8 validity check on the first 8 KB
    ///   4. Fallback to Latin-1 (ISO-8859-1)
    ///
    /// @param filePath  Absolute path to the HTML file
    /// @return IANA encoding name (e.g. "UTF-8", "UTF-16LE", "ISO-8859-1")
    static QString detect(const QString& filePath);

private:
    static QString detectBOM(const QByteArray& header);
    static QString detectMetaCharset(const QByteArray& header);
    static bool    isValidUtf8(const QByteArray& data);
};
