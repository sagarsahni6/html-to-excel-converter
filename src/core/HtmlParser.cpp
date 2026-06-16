// ╔══════════════════════════════════════════════════════════════════════╗
// ║  HtmlParser — libxml2 SAX streaming parser implementation          ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include "core/HtmlParser.h"
#include "core/EncodingDetector.h"

#include <QFileInfo>
#include <QRegularExpression>

#include <libxml/HTMLparser.h>
#include <libxml/parser.h>

#include <cstring>

// ═══════════════════════════════════════════════════════════════════════
//  Construction
// ═══════════════════════════════════════════════════════════════════════

HtmlParser::HtmlParser(const Options& opts, QObject* parent)
    : QObject(parent)
    , m_opts(opts)
{
}

// ═══════════════════════════════════════════════════════════════════════
//  Public API
// ═══════════════════════════════════════════════════════════════════════

void HtmlParser::cancel()
{
    m_cancelled.store(true, std::memory_order_release);
}

void HtmlParser::parseFile(const QString& path)
{
    // Reset state
    m_state = ParseState{};
    m_cancelled.store(false, std::memory_order_release);

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        emit errorOccurred(tr("Cannot open file: %1").arg(path));
        return;
    }

    const qint64 fileSize = file.size();
    emit logMessage(tr("Opening %1 (%2 bytes)").arg(QFileInfo(path).fileName())
                        .arg(fileSize), QStringLiteral("info"));

    // Detect encoding
    QString encoding = m_opts.encoding;
    if (encoding == QStringLiteral("auto")) {
        encoding = EncodingDetector::detect(path);
        emit logMessage(tr("Detected encoding: %1").arg(encoding), QStringLiteral("info"));
    }

    // ── Set up SAX handler ────────────────────────────────────────────
    htmlSAXHandler sax;
    std::memset(&sax, 0, sizeof(sax));
    sax.startElement = &HtmlParser::saxStartElement;
    sax.endElement   = &HtmlParser::saxEndElement;
    sax.characters   = &HtmlParser::saxCharacters;

    // Create push-parser context for true streaming.
    htmlParserCtxtPtr ctx = htmlCreatePushParserCtxt(
        &sax,
        this,                              // user data → passed to callbacks
        nullptr, 0,                        // no initial chunk
        nullptr,                           // filename (optional)
        XML_CHAR_ENCODING_NONE);

    if (!ctx) {
        emit errorOccurred(tr("Failed to create HTML parser context"));
        file.close();
        return;
    }

    // Enable recovery mode for malformed HTML.
    htmlCtxtUseOptions(ctx,
        HTML_PARSE_RECOVER  |
        HTML_PARSE_NOERROR  |
        HTML_PARSE_NOWARNING |
        HTML_PARSE_NONET);

    // ── Streaming read loop ───────────────────────────────────────────
    QByteArray buffer;
    buffer.resize(static_cast<int>(m_opts.chunkSize));

    qint64 bytesRead = 0;
    int    lastPct   = -1;

    while (!file.atEnd() && !isCancelled()) {
        const qint64 n = file.read(buffer.data(), buffer.size());
        if (n <= 0)
            break;

        bytesRead += n;

        // Feed chunk to SAX parser.
        int rc = htmlParseChunk(ctx, buffer.constData(), static_cast<int>(n), 0);
        if (rc != 0 && rc != XML_ERR_OK) {
            emit logMessage(tr("Parser warning at byte %1 (rc=%2)")
                                .arg(bytesRead).arg(rc),
                            QStringLiteral("warn"));
            // Continue — recovery mode handles most issues.
        }

        // Emit progress every 1%.
        if (fileSize > 0) {
            int pct = static_cast<int>(bytesRead * 100 / fileSize);
            pct = qMin(pct, 99);  // reserve 100% for completion signal
            if (pct != lastPct) {
                lastPct = pct;
                emit progress(pct);
            }
        }

        // Respect max-row limit across all tables.
        if (static_cast<size_t>(m_state.totalRows) >= m_opts.maxRows) {
            emit logMessage(tr("Max row limit reached (%1). Stopping parse.")
                                .arg(m_opts.maxRows),
                            QStringLiteral("warn"));
            break;
        }
    }

    // Final chunk (terminate = 1) signals end-of-input.
    if (!isCancelled()) {
        htmlParseChunk(ctx, nullptr, 0, 1);
    }

    htmlFreeParserCtxt(ctx);
    file.close();

    if (isCancelled()) {
        emit logMessage(tr("Parsing cancelled by user"), QStringLiteral("warn"));
    } else {
        emit progress(100);
        emit parsingComplete(m_state.tableIdx + 1, m_state.totalRows);
        emit logMessage(tr("Parsing complete: %1 table(s), %2 row(s)")
                            .arg(m_state.tableIdx + 1).arg(m_state.totalRows),
                        QStringLiteral("info"));
    }
}

// ═══════════════════════════════════════════════════════════════════════
//  SAX Callback Trampolines
// ═══════════════════════════════════════════════════════════════════════

void HtmlParser::saxStartElement(void* ctx, const xmlChar* name, const xmlChar** /*attrs*/)
{
    auto* self = static_cast<HtmlParser*>(ctx);
    if (self->isCancelled()) return;

    const QString tag = QString::fromUtf8(reinterpret_cast<const char*>(name)).toLower();
    self->handleStartElement(tag);
}

void HtmlParser::saxEndElement(void* ctx, const xmlChar* name)
{
    auto* self = static_cast<HtmlParser*>(ctx);
    if (self->isCancelled()) return;

    const QString tag = QString::fromUtf8(reinterpret_cast<const char*>(name)).toLower();
    self->handleEndElement(tag);
}

void HtmlParser::saxCharacters(void* ctx, const xmlChar* ch, int len)
{
    auto* self = static_cast<HtmlParser*>(ctx);
    if (self->isCancelled()) return;

    const QString text = QString::fromUtf8(reinterpret_cast<const char*>(ch), len);
    self->handleCharacters(text);
}

// ═══════════════════════════════════════════════════════════════════════
//  Instance-Level SAX Handlers
// ═══════════════════════════════════════════════════════════════════════

void HtmlParser::handleStartElement(const QString& tag)
{
    if (tag == QStringLiteral("table")) {
        m_state.tableDepth++;

        // Skip nested tables in "skip inner" mode.
        if (m_state.tableDepth > 1 && m_opts.nestedMode == 0) {
            return;
        }

        // New top-level (or separate-sheet nested) table.
        m_state.tableIdx++;
        m_state.inTable    = true;
        m_state.headerDone = false;
        m_state.headers.clear();
        m_state.rowCount   = 0;

        emit tableFound(m_state.tableIdx, 0);
        emit logMessage(tr("Table %1 found").arg(m_state.tableIdx + 1),
                        QStringLiteral("info"));
        return;
    }

    // Ignore content inside nested tables in skip mode.
    if (m_state.tableDepth > 1 && m_opts.nestedMode == 0)
        return;

    if (!m_state.inTable)
        return;

    if (tag == QStringLiteral("tr")) {
        m_state.inRow = true;
        m_state.currentRow.clear();
        return;
    }

    if (tag == QStringLiteral("td") || tag == QStringLiteral("th")) {
        m_state.inCell  = true;
        m_state.inTH    = (tag == QStringLiteral("th"));
        m_state.cellBuffer.clear();
        return;
    }

    // <br> inside a cell → newline
    if (m_state.inCell && (tag == QStringLiteral("br"))) {
        m_state.cellBuffer.append(QLatin1Char('\n'));
    }
}

void HtmlParser::handleEndElement(const QString& tag)
{
    if (tag == QStringLiteral("table")) {
        if (m_state.tableDepth > 1 && m_opts.nestedMode == 0) {
            m_state.tableDepth--;
            return;
        }
        m_state.tableDepth--;
        m_state.inTable = false;
        return;
    }

    if (m_state.tableDepth > 1 && m_opts.nestedMode == 0)
        return;

    if (!m_state.inTable)
        return;

    if (tag == QStringLiteral("td") || tag == QStringLiteral("th")) {
        // Commit cell — trim whitespace.
        QString val = m_state.cellBuffer.trimmed();
        // Normalise internal whitespace: collapse runs of spaces/tabs to single space.
        static const QRegularExpression wsRx(QStringLiteral("[ \t]+"));
        val.replace(wsRx, QStringLiteral(" "));
        m_state.currentRow.append(val);
        m_state.inCell = false;
        m_state.inTH   = false;
        return;
    }

    if (tag == QStringLiteral("tr")) {
        m_state.inRow = false;

        if (m_state.currentRow.isEmpty())
            return;

        // Auto-detect header row: treat the very first row of each table as the
        // header when headerRowAuto is enabled.  (The <th>/<td> distinction is
        // already implicit — most well-formed HTML uses <th> in the first row.)
        if (!m_state.headerDone && m_opts.headerRowAuto && m_state.rowCount == 0) {
            m_state.headers    = m_state.currentRow;
            m_state.headerDone = true;
            emit headerParsed(m_state.tableIdx, m_state.headers);
        } else {
            m_state.rowCount++;
            m_state.totalRows++;
            emit rowParsed(m_state.tableIdx, m_state.currentRow);
        }
        return;
    }
}

void HtmlParser::handleCharacters(const QString& text)
{
    if (m_state.inCell) {
        m_state.cellBuffer.append(text);
    }
}
