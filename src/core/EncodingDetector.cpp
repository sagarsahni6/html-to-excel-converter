// ╔══════════════════════════════════════════════════════════════════════╗
// ║  EncodingDetector — implementation                                 ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include "core/EncodingDetector.h"

#include <QFile>
#include <QRegularExpression>

// ---------------------------------------------------------------------------
//  Forward declaration — internal helper
// ---------------------------------------------------------------------------
static QString normalizeEncoding(const QString& raw);

// ---------------------------------------------------------------------------
//  Public API
// ---------------------------------------------------------------------------

QString EncodingDetector::detect(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QStringLiteral("UTF-8"); // safe default
    }

    // Read the first 8 KB — enough for BOM + meta + heuristic check.
    const QByteArray header = file.read(8192);
    file.close();

    // 1) BOM detection
    QString enc = detectBOM(header);
    if (!enc.isEmpty())
        return enc;

    // 2) <meta charset> / <meta http-equiv> scanning
    enc = detectMetaCharset(header);
    if (!enc.isEmpty())
        return enc;

    // 3) UTF-8 validity heuristic
    if (isValidUtf8(header))
        return QStringLiteral("UTF-8");

    // 4) Fallback
    return QStringLiteral("ISO-8859-1");
}

// ---------------------------------------------------------------------------
//  BOM Detection
// ---------------------------------------------------------------------------

QString EncodingDetector::detectBOM(const QByteArray& header)
{
    if (header.size() < 2)
        return {};

    const auto* b = reinterpret_cast<const unsigned char*>(header.constData());

    // UTF-32 LE  (FF FE 00 00) — check *before* UTF-16 LE
    if (header.size() >= 4 && b[0] == 0xFF && b[1] == 0xFE && b[2] == 0x00 && b[3] == 0x00)
        return QStringLiteral("UTF-32LE");

    // UTF-32 BE  (00 00 FE FF)
    if (header.size() >= 4 && b[0] == 0x00 && b[1] == 0x00 && b[2] == 0xFE && b[3] == 0xFF)
        return QStringLiteral("UTF-32BE");

    // UTF-8 BOM  (EF BB BF)
    if (header.size() >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF)
        return QStringLiteral("UTF-8");

    // UTF-16 LE  (FF FE)
    if (b[0] == 0xFF && b[1] == 0xFE)
        return QStringLiteral("UTF-16LE");

    // UTF-16 BE  (FE FF)
    if (b[0] == 0xFE && b[1] == 0xFF)
        return QStringLiteral("UTF-16BE");

    return {};
}

// ---------------------------------------------------------------------------
//  Meta Charset Detection
// ---------------------------------------------------------------------------

QString EncodingDetector::detectMetaCharset(const QByteArray& header)
{
    // Work on a lowercase copy for case-insensitive matching.
    // Only scan the first 4 KB for <meta> tags (per HTML spec recommendation).
    const int scanLen = qMin(header.size(), 4096);
    const QString text = QString::fromLatin1(header.constData(), scanLen).toLower();

    // Pattern 1:  <meta charset="UTF-8">
    {
        static const QRegularExpression rx(
            R"(<meta\s[^>]*charset\s*=\s*["']?\s*([A-Za-z0-9_\-]+))",
            QRegularExpression::CaseInsensitiveOption);
        auto m = rx.match(text);
        if (m.hasMatch()) {
            return normalizeEncoding(m.captured(1));
        }
    }

    // Pattern 2:  <meta http-equiv="Content-Type" content="text/html; charset=UTF-8">
    {
        static const QRegularExpression rx(
            R"(<meta\s[^>]*http-equiv\s*=\s*["']?content-type["']?\s[^>]*charset\s*=\s*([A-Za-z0-9_\-]+))",
            QRegularExpression::CaseInsensitiveOption);
        auto m = rx.match(text);
        if (m.hasMatch()) {
            return normalizeEncoding(m.captured(1));
        }
    }

    // Pattern 3:  content="...; charset=..." (order reversed from pattern 2)
    {
        static const QRegularExpression rx(
            R"(<meta\s[^>]*content\s*=\s*["'][^"']*charset\s*=\s*([A-Za-z0-9_\-]+))",
            QRegularExpression::CaseInsensitiveOption);
        auto m = rx.match(text);
        if (m.hasMatch()) {
            return normalizeEncoding(m.captured(1));
        }
    }

    return {};
}

// ---------------------------------------------------------------------------
//  UTF-8 Validity Heuristic
// ---------------------------------------------------------------------------

bool EncodingDetector::isValidUtf8(const QByteArray& data)
{
    const auto* bytes = reinterpret_cast<const unsigned char*>(data.constData());
    const int   len   = data.size();

    for (int i = 0; i < len; /* advanced inside */) {
        unsigned char c = bytes[i];

        if (c <= 0x7F) {
            ++i;
            continue;
        }

        // Determine expected continuation byte count.
        int extra = 0;
        if      ((c & 0xE0) == 0xC0) extra = 1;  // 110xxxxx → 1 extra
        else if ((c & 0xF0) == 0xE0) extra = 2;  // 1110xxxx → 2 extra
        else if ((c & 0xF8) == 0xF0) extra = 3;  // 11110xxx → 3 extra
        else return false;  // invalid lead byte

        if (i + extra >= len)
            break;  // truncated at edge — not an error

        for (int j = 1; j <= extra; ++j) {
            if ((bytes[i + j] & 0xC0) != 0x80)
                return false;  // not a valid continuation byte
        }
        i += 1 + extra;
    }

    return true;
}

// ---------------------------------------------------------------------------
//  Encoding name normalisation (file-local helper)
// ---------------------------------------------------------------------------

static QString normalizeEncoding(const QString& raw)
{
    const QString lower = raw.trimmed().toLower();

    if (lower == "utf8"  || lower == "utf-8")        return QStringLiteral("UTF-8");
    if (lower == "utf16" || lower == "utf-16")       return QStringLiteral("UTF-16");
    if (lower == "ascii" || lower == "us-ascii")      return QStringLiteral("UTF-8");
    if (lower == "latin1" || lower == "iso-8859-1")   return QStringLiteral("ISO-8859-1");
    if (lower == "windows-1252" || lower == "cp1252")  return QStringLiteral("windows-1252");
    if (lower.startsWith("gb"))                        return QStringLiteral("GB18030");

    return raw.toUpper();
}
