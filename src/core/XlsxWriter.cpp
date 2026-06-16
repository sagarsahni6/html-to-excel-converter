// ╔══════════════════════════════════════════════════════════════════════╗
// ║  XlsxWriter — libxlsxwriter implementation                        ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include "core/XlsxWriter.h"

#include <QRegularExpression>
#include <QLocale>

#include <xlsxwriter.h>

#include <cmath>
#include <algorithm>

// ═══════════════════════════════════════════════════════════════════════
//  Construction / Destruction
// ═══════════════════════════════════════════════════════════════════════

XlsxWriter::XlsxWriter(const Options& opts, QObject* parent)
    : QObject(parent)
    , m_opts(opts)
{
}

XlsxWriter::~XlsxWriter()
{
    // Safety -- close if caller forgot. Do NOT emit signals during
    // destruction (the connected objects may already be destroyed).
    if (m_wb) {
        workbook_close(m_wb);
        m_wb = nullptr;
    }
}

// ═══════════════════════════════════════════════════════════════════════
//  Public API
// ═══════════════════════════════════════════════════════════════════════

bool XlsxWriter::open(const QString& path)
{
    m_path = path;
    m_sheetCount = 0;

    lxw_workbook_options options = {};
    options.constant_memory = LXW_TRUE;           // optimise for large files
    options.use_zip64       = LXW_TRUE;

    m_wb = workbook_new_opt(path.toUtf8().constData(), &options);
    if (!m_wb) {
        emit logMessage(tr("Failed to create workbook: %1").arg(path),
                        QStringLiteral("error"));
        return false;
    }

    createFormats();
    emit logMessage(tr("Workbook opened: %1").arg(path), QStringLiteral("info"));
    return true;
}

bool XlsxWriter::writeTable(const TableData& table)
{
    if (!m_wb) return false;

    const int totalRows = table.rows.size();

    // Sheet splitting if needed.
    const int limit = static_cast<int>(m_opts.perSheetLimit);
    if (totalRows <= limit) {
        // Single sheet for this table.
        QString name = table.sheetName.isEmpty()
                         ? tr("Table_%1").arg(table.tableIndex + 1)
                         : table.sheetName;
        return writeSingleSheet(table, name, 0, totalRows);
    }

    // Multi-part split.
    int partIdx = 0;
    for (int start = 0; start < totalRows; start += limit) {
        partIdx++;
        int end = qMin(start + limit, totalRows);
        QString name = tr("Table_%1_Part_%2").arg(table.tableIndex + 1).arg(partIdx);
        if (!writeSingleSheet(table, name, start, end))
            return false;
    }
    return true;
}

bool XlsxWriter::close()
{
    if (!m_wb) return true;

    lxw_error err = workbook_close(m_wb);
    m_wb = nullptr;

    if (err != LXW_NO_ERROR) {
        emit logMessage(tr("Error closing workbook: %1").arg(lxw_strerror(err)),
                        QStringLiteral("error"));
        return false;
    }

    emit logMessage(tr("Workbook saved: %1 sheet(s)").arg(m_sheetCount),
                    QStringLiteral("info"));
    return true;
}

// ═══════════════════════════════════════════════════════════════════════
//  Single Sheet Writer
// ═══════════════════════════════════════════════════════════════════════

bool XlsxWriter::writeSingleSheet(const TableData& table, const QString& sheetName,
                                   int startRow, int endRow)
{
    lxw_worksheet* ws = workbook_add_worksheet(m_wb, sheetName.toUtf8().constData());
    if (!ws) {
        emit logMessage(tr("Failed to add sheet: %1").arg(sheetName),
                        QStringLiteral("error"));
        return false;
    }
    m_sheetCount++;

    const int cols = table.columnCount();
    const int dataRowCount = endRow - startRow;
    int xlRow = 0;   // current Excel row (0-based)

    // ── Row 0: Title (merged) ─────────────────────────────────────────
    {
        QString title = tr("%1  —  %2 rows × %3 columns")
                            .arg(sheetName).arg(dataRowCount).arg(cols);
        if (cols > 1) {
            worksheet_merge_range(ws, 0, 0, 0, cols - 1, title.toUtf8().constData(), m_titleFmt);
        } else {
            worksheet_write_string(ws, 0, 0, title.toUtf8().constData(), m_titleFmt);
        }
        worksheet_set_row(ws, 0, 30, nullptr);   // taller title row
        xlRow = 1;
    }

    // ── Row 1: Headers ────────────────────────────────────────────────
    {
        for (int c = 0; c < cols; ++c) {
            QString hdr = (c < table.headers.size()) ? table.headers[c]
                                                      : tr("Column_%1").arg(c + 1);
            worksheet_write_string(ws, xlRow, c, hdr.toUtf8().constData(), m_headerFmt);
        }
        xlRow++;
    }

    // ── Auto column widths ────────────────────────────────────────────
    if (m_opts.autoColWidth) {
        for (int c = 0; c < cols; ++c) {
            float w = inferColumnWidth(table, c, 200);
            worksheet_set_column(ws, c, c, static_cast<double>(w), nullptr);
        }
    }

    // ── Data rows ─────────────────────────────────────────────────────
    for (int r = startRow; r < endRow; ++r) {
        const QStringList& row = table.rows[r];
        bool isEven = ((r - startRow) % 2 == 0);
        lxw_format* rowFmt = isEven ? m_evenRowFmt : m_oddRowFmt;

        for (int c = 0; c < cols; ++c) {
            QString val = (c < row.size()) ? row[c] : QString();

            if (val.isEmpty()) {
                worksheet_write_blank(ws, xlRow, c, rowFmt);
            } else if (m_opts.typeDetection && isNumeric(val)) {
                double num = parseNumber(val);
                worksheet_write_number(ws, xlRow, c, num, m_numFmt);
            } else if (m_opts.typeDetection && isDate(val)) {
                // Write dates as strings with date format for now.
                // Full lxw_datetime parsing would require date decomposition.
                worksheet_write_string(ws, xlRow, c, val.toUtf8().constData(), m_dateFmt);
            } else {
                worksheet_write_string(ws, xlRow, c, val.toUtf8().constData(), rowFmt);
            }
        }
        xlRow++;

        // Progress signal every 1000 rows.
        if ((r - startRow) % 1000 == 0 && dataRowCount > 0) {
            int pct = static_cast<int>((r - startRow) * 100LL / dataRowCount);
            emit progress(pct);
        }
    }

    // ── Freeze pane below header ──────────────────────────────────────
    if (m_opts.freezeHeader) {
        worksheet_freeze_panes(ws, 2, 0);   // row 2 = first data row (after title + header)
    }

    // ── Auto-filter on header row ─────────────────────────────────────
    if (m_opts.addFilter && cols > 0) {
        worksheet_autofilter(ws, 1, 0, 1 + dataRowCount, cols - 1);
    }

    emit logMessage(tr("Sheet '%1': %2 rows written").arg(sheetName).arg(dataRowCount),
                    QStringLiteral("info"));
    emit progress(100);
    return true;
}

// ═══════════════════════════════════════════════════════════════════════
//  Format Creation
// ═══════════════════════════════════════════════════════════════════════

void XlsxWriter::createFormats()
{
    if (!m_wb) return;

    // ── Title ─────────────────────────────────────────────────────────
    m_titleFmt = workbook_add_format(m_wb);
    format_set_bold(m_titleFmt);
    format_set_font_size(m_titleFmt, 14);
    format_set_font_color(m_titleFmt, 0x6C63FF);   // Accent
    format_set_align(m_titleFmt, LXW_ALIGN_CENTER);
    format_set_align(m_titleFmt, LXW_ALIGN_VERTICAL_CENTER);
    format_set_bg_color(m_titleFmt, 0x0F1117);      // Deepest surface
    format_set_font_name(m_titleFmt, "Segoe UI");

    // ── Header ────────────────────────────────────────────────────────
    m_headerFmt = workbook_add_format(m_wb);
    format_set_bold(m_headerFmt);
    format_set_font_color(m_headerFmt, 0xFFFFFF);   // White text
    format_set_bg_color(m_headerFmt, 0x6C63FF);     // Accent background
    format_set_align(m_headerFmt, LXW_ALIGN_CENTER);
    format_set_align(m_headerFmt, LXW_ALIGN_VERTICAL_CENTER);
    format_set_font_name(m_headerFmt, "Segoe UI");
    format_set_font_size(m_headerFmt, 11);
    format_set_bottom(m_headerFmt, LXW_BORDER_THIN);
    format_set_bottom_color(m_headerFmt, 0x2D3148);

    // ── Even row ──────────────────────────────────────────────────────
    m_evenRowFmt = workbook_add_format(m_wb);
    format_set_bg_color(m_evenRowFmt, 0x1E2033);
    format_set_font_color(m_evenRowFmt, 0xE2E8F0);
    format_set_font_name(m_evenRowFmt, "Segoe UI");
    format_set_font_size(m_evenRowFmt, 10);

    // ── Odd row ───────────────────────────────────────────────────────
    m_oddRowFmt = workbook_add_format(m_wb);
    format_set_bg_color(m_oddRowFmt, 0x14172B);
    format_set_font_color(m_oddRowFmt, 0xE2E8F0);
    format_set_font_name(m_oddRowFmt, "Segoe UI");
    format_set_font_size(m_oddRowFmt, 10);

    // ── Numeric ───────────────────────────────────────────────────────
    m_numFmt = workbook_add_format(m_wb);
    format_set_align(m_numFmt, LXW_ALIGN_RIGHT);
    format_set_font_color(m_numFmt, 0xE2E8F0);
    format_set_bg_color(m_numFmt, 0x1E2033);
    format_set_font_name(m_numFmt, "Segoe UI");
    format_set_font_size(m_numFmt, 10);
    format_set_num_format(m_numFmt, "#,##0.##");

    // ── Date ──────────────────────────────────────────────────────────
    m_dateFmt = workbook_add_format(m_wb);
    format_set_align(m_dateFmt, LXW_ALIGN_CENTER);
    format_set_font_color(m_dateFmt, 0xA78BFA);      // Accent-2
    format_set_bg_color(m_dateFmt, 0x1E2033);
    format_set_font_name(m_dateFmt, "Segoe UI");
    format_set_font_size(m_dateFmt, 10);
    format_set_num_format(m_dateFmt, "yyyy-mm-dd");
}

// ═══════════════════════════════════════════════════════════════════════
//  Type Detection
// ═══════════════════════════════════════════════════════════════════════

bool XlsxWriter::isNumeric(const QString& val) const
{
    if (val.isEmpty()) return false;

    // Strip common formatting: commas, currency symbols, whitespace.
    QString clean = val;
    clean.remove(QLatin1Char(','));
    clean.remove(QLatin1Char('$'));
    clean.remove(QChar(0x20AC));  // €
    clean.remove(QChar(0x00A3));  // £
    clean.remove(QChar(0x20B9));  // ₹
    clean = clean.trimmed();

    // Handle percentage
    if (clean.endsWith(QLatin1Char('%')))
        clean.chop(1);

    // Handle sign
    if (clean.startsWith(QLatin1Char('+')) || clean.startsWith(QLatin1Char('-')))
        clean = clean.mid(1);

    if (clean.isEmpty()) return false;

    // Check: digits and at most one decimal point.
    bool hasDot = false;
    for (const QChar& ch : clean) {
        if (ch == QLatin1Char('.')) {
            if (hasDot) return false;
            hasDot = true;
        } else if (!ch.isDigit()) {
            return false;
        }
    }
    return true;
}

double XlsxWriter::parseNumber(const QString& val) const
{
    QString clean = val;
    clean.remove(QLatin1Char(','));
    clean.remove(QLatin1Char('$'));
    clean.remove(QChar(0x20AC));  // €
    clean.remove(QChar(0x00A3));  // £
    clean.remove(QChar(0x20B9));  // ₹;

    bool isPct = clean.trimmed().endsWith(QLatin1Char('%'));
    if (isPct) clean.chop(1);

    clean = clean.trimmed();
    bool ok = false;
    double num = clean.toDouble(&ok);

    if (isPct && ok) num /= 100.0;
    return ok ? num : 0.0;
}

bool XlsxWriter::isDate(const QString& val) const
{
    if (val.isEmpty()) return false;

    // Common date patterns:
    //   YYYY-MM-DD, DD/MM/YYYY, MM/DD/YYYY, YYYY/MM/DD
    static const QRegularExpression rx(
        R"(^\d{4}[-/]\d{1,2}[-/]\d{1,2}$|^\d{1,2}[-/]\d{1,2}[-/]\d{4}$)");
    return rx.match(val.trimmed()).hasMatch();
}

// ═══════════════════════════════════════════════════════════════════════
//  Column Width Inference
// ═══════════════════════════════════════════════════════════════════════

float XlsxWriter::inferColumnWidth(const TableData& t, int col, int sampleRows) const
{
    float maxLen = 8.0f;  // minimum width

    // Check header width.
    if (col < t.headers.size()) {
        float w = static_cast<float>(t.headers[col].length()) * 1.1f + 2.0f;
        maxLen = std::max(maxLen, w);
    }

    // Sample data rows.
    int rowsToSample = qMin(sampleRows, t.rows.size());
    for (int r = 0; r < rowsToSample; ++r) {
        if (col < t.rows[r].size()) {
            float w = static_cast<float>(t.rows[r][col].length()) * 1.05f + 1.0f;
            maxLen = std::max(maxLen, w);
        }
    }

    // Cap at 60 characters.
    return std::min(maxLen, 60.0f);
}
