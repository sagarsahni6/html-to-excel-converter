// ╔══════════════════════════════════════════════════════════════════════╗
// ║  ConversionJob — orchestrates HTML parse → XLSX write pipeline     ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include "core/ConversionJob.h"
#include "core/HtmlParser.h"
#include "core/XlsxWriter.h"
#include "core/TableModel.h"
#include "utils/FileUtils.h"

#include <QFile>
#include <QFileInfo>
#include <QVector>

// ═══════════════════════════════════════════════════════════════════════
//  Construction
// ═══════════════════════════════════════════════════════════════════════

ConversionJob::ConversionJob(const Config& cfg, QObject* parent)
    : QObject(parent)
    , m_cfg(cfg)
{
    setAutoDelete(false);  // MainWindow owns this object's lifetime
}

// ═══════════════════════════════════════════════════════════════════════
//  Cancellation
// ═══════════════════════════════════════════════════════════════════════

void ConversionJob::cancel()
{
    m_cancelled.store(true, std::memory_order_release);
}

// ═══════════════════════════════════════════════════════════════════════
//  Main Worker (runs in QThreadPool thread)
// ═══════════════════════════════════════════════════════════════════════

void ConversionJob::run()
{
    QElapsedTimer timer;
    timer.start();

    emit statusMessage(tr("Starting conversion…"), QStringLiteral("info"));

    // ── Validate input ────────────────────────────────────────────────
    if (!QFile::exists(m_cfg.inputPath)) {
        emit failed(tr("Input file not found: %1").arg(m_cfg.inputPath));
        return;
    }

    // Check disk space (rough estimate: output ≈ input size × 0.5)
    {
        qint64 inputSize = QFileInfo(m_cfg.inputPath).size();
        qint64 neededBytes = qMax(inputSize / 2, qint64(10 * 1024 * 1024));
        if (!FileUtils::hasDiskSpace(m_cfg.outputPath, neededBytes)) {
            emit failed(tr("Insufficient disk space. Need at least %1 free.")
                            .arg(FileUtils::formatSize(neededBytes)));
            return;
        }
    }

    // ── Phase 1: Parse HTML ───────────────────────────────────────────
    emit statusMessage(tr("Phase 1/2: Parsing HTML…"), QStringLiteral("info"));

    HtmlParser::Options parseOpts;
    parseOpts.maxRows       = m_cfg.maxRows;
    parseOpts.headerRowAuto = m_cfg.autoHeader;
    parseOpts.encoding      = m_cfg.encoding;
    parseOpts.nestedMode    = m_cfg.nestedMode;

    HtmlParser parser(parseOpts);

    // Collect all tables in memory.  For very large files the per-table
    // memory is freed after each table is written (see below).
    QVector<TableData> tables;
    int currentTableIdx = -1;

    // Connect parser signals (direct connection — same thread inside run()).
    connect(&parser, &HtmlParser::tableFound, this,
            [&](int idx, int est) {
                currentTableIdx = idx;
                TableData td;
                td.tableIndex = idx;
                td.estimatedTotalRows = est;
                tables.append(td);
                emit tableDiscovered(idx, est);
            }, Qt::DirectConnection);

    connect(&parser, &HtmlParser::headerParsed, this,
            [&](int idx, const QStringList& hdrs) {
                if (idx >= 0 && idx < tables.size())
                    tables[idx].headers = hdrs;
            }, Qt::DirectConnection);

    connect(&parser, &HtmlParser::rowParsed, this,
            [&](int idx, const QStringList& cells) {
                if (idx >= 0 && idx < tables.size())
                    tables[idx].appendRow(cells);
            }, Qt::DirectConnection);

    connect(&parser, &HtmlParser::progress, this,
            [this](int pct) {
                // Parse is phase 1 (0–50% of total).
                emit progress(pct / 2);
            }, Qt::DirectConnection);

    connect(&parser, &HtmlParser::logMessage, this,
            &ConversionJob::statusMessage, Qt::DirectConnection);

    connect(&parser, &HtmlParser::errorOccurred, this,
            [this](const QString& msg) {
                emit statusMessage(msg, QStringLiteral("error"));
            }, Qt::DirectConnection);

    parser.parseFile(m_cfg.inputPath);

    if (isCancelled()) {
        emit statusMessage(tr("Cancelled during parsing"), QStringLiteral("warn"));
        emit failed(tr("Cancelled by user"));
        return;
    }

    if (tables.isEmpty()) {
        emit failed(tr("No tables found in the HTML file"));
        return;
    }

    // ── Phase 2: Write XLSX ───────────────────────────────────────────
    emit statusMessage(tr("Phase 2/2: Writing Excel…"), QStringLiteral("info"));

    XlsxWriter::Options writerOpts;
    writerOpts.typeDetection = m_cfg.typeDetection;
    writerOpts.autoColWidth  = m_cfg.autoColWidth;
    writerOpts.freezeHeader  = m_cfg.freezeHeader;
    writerOpts.addFilter     = m_cfg.addFilter;
    writerOpts.perSheetLimit = m_cfg.perSheetLimit;

    XlsxWriter writer(writerOpts);

    connect(&writer, &XlsxWriter::logMessage, this,
            &ConversionJob::statusMessage, Qt::DirectConnection);

    connect(&writer, &XlsxWriter::progress, this,
            [this](int pct) {
                // Write is phase 2 (50–100% of total).
                emit progress(50 + pct / 2);
            }, Qt::DirectConnection);

    if (!writer.open(m_cfg.outputPath)) {
        emit failed(tr("Failed to create output file: %1").arg(m_cfg.outputPath));
        return;
    }

    long long totalRows = 0;
    for (int i = 0; i < tables.size(); ++i) {
        if (isCancelled()) break;

        TableData& td = tables[i];
        td.sheetName = tr("Table_%1").arg(i + 1);
        totalRows += td.rows.size();

        emit statusMessage(tr("Writing table %1 (%2 rows)…")
                               .arg(i + 1).arg(td.rows.size()),
                           QStringLiteral("info"));

        if (!writer.writeTable(td)) {
            writer.close();
            // Clean up partial output.
            FileUtils::safeDelete(m_cfg.outputPath);
            emit failed(tr("Error writing table %1 to XLSX").arg(i + 1));
            return;
        }

        // Free row data after writing to reclaim memory.
        td.clearRows();
    }

    if (isCancelled()) {
        writer.close();
        FileUtils::safeDelete(m_cfg.outputPath);
        emit statusMessage(tr("Cancelled — partial output removed"),
                           QStringLiteral("warn"));
        emit failed(tr("Cancelled by user"));
        return;
    }

    if (!writer.close()) {
        FileUtils::safeDelete(m_cfg.outputPath);
        emit failed(tr("Failed to finalise XLSX file"));
        return;
    }

    double elapsed = timer.elapsed() / 1000.0;
    emit progress(100);
    emit statusMessage(tr("Conversion complete in %1 s").arg(elapsed, 0, 'f', 1),
                       QStringLiteral("info"));
    emit done(tables.size(), totalRows, m_cfg.outputPath, elapsed);
}
