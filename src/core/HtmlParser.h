#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  HtmlParser — libxml2 SAX streaming parser for HTML tables         ║
// ╚══════════════════════════════════════════════════════════════════════╝
//
//  SAX event flow for <table><tr><th>Name</th></tr><tr><td>Val</td></tr></table>:
//
//    startElement("table")
//      startElement("tr")
//        startElement("th")  → inCell=true, inTH=true
//          characters("Name")
//        endElement("th")    → commit cell → header
//      endElement("tr")      → commit header row
//      startElement("tr")
//        startElement("td")  → inCell=true
//          characters("Val")
//        endElement("td")    → commit cell → data
//      endElement("tr")      → emit rowParsed
//    endElement("table")     → emit tableFound complete
//

#include <QObject>
#include <QString>
#include <QStringList>
#include <QFile>
#include <atomic>

// Forward-declare libxml2 types to avoid polluting headers
typedef unsigned char xmlChar;

class HtmlParser : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY(HtmlParser)

public:
    /// Parser configuration options.
    struct Options {
        size_t  maxRows        = 1'000'000;
        size_t  chunkSize      = 64 * 1024;   // 64 KB read buffer
        bool    headerRowAuto  = true;
        QString encoding       = QStringLiteral("auto");   // "auto" = detect
        // Nested table handling: 0 = skip inner, 1 = flatten, 2 = separate sheets
        int     nestedMode     = 0;
    };

    explicit HtmlParser(const Options& opts, QObject* parent = nullptr);
    ~HtmlParser() override = default;

    /// Parse the HTML file at `path` (runs synchronously in calling thread).
    void parseFile(const QString& path);

    /// Request graceful cancellation (thread-safe).
    void cancel();

    /// True if cancel() was called.
    bool isCancelled() const { return m_cancelled.load(std::memory_order_acquire); }

signals:
    void tableFound(int tableIndex, int estimatedRows);
    void rowParsed(int tableIndex, const QStringList& cells);
    void headerParsed(int tableIndex, const QStringList& headers);
    void parsingComplete(int totalTables, long long totalRows);
    void progress(int percent);
    void logMessage(const QString& msg, const QString& level);
    void errorOccurred(const QString& msg);

private:
    // ── SAX callback trampolines (static → instance) ──────────────────────
    static void saxStartElement(void* ctx, const xmlChar* name, const xmlChar** attrs);
    static void saxEndElement(void* ctx, const xmlChar* name);
    static void saxCharacters(void* ctx, const xmlChar* ch, int len);

    // ── Instance handlers ─────────────────────────────────────────────────
    void handleStartElement(const QString& tag);
    void handleEndElement(const QString& tag);
    void handleCharacters(const QString& text);

    // ── Parse state ───────────────────────────────────────────────────────
    struct ParseState {
        bool        inTable     = false;
        bool        inRow       = false;
        bool        inCell      = false;
        bool        inTH        = false;
        int         tableDepth  = 0;      // nesting depth (>1 = nested table)
        QString     cellBuffer;
        QStringList currentRow;
        int         tableIdx    = -1;
        bool        headerDone  = false;
        QStringList headers;
        long long   rowCount    = 0;
        long long   totalRows   = 0;      // across all tables
    } m_state;

    Options           m_opts;
    std::atomic<bool> m_cancelled{false};
};
