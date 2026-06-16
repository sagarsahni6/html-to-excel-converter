#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  XlsxWriter — libxlsxwriter wrapper with styled output            ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QObject>
#include <QString>

#include "core/TableModel.h"

// Forward-declare libxlsxwriter types so we don't leak the header.
struct lxw_workbook;
struct lxw_format;

class XlsxWriter : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY(XlsxWriter)

public:
    struct Options {
        bool typeDetection = true;   ///< Auto-cast numerics and dates
        bool autoColWidth  = true;   ///< Sample-based column sizing
        bool freezeHeader  = true;   ///< Freeze pane below header row
        bool addFilter     = true;   ///< Auto-filter on header row
        size_t perSheetLimit = 500'000;  ///< Max rows per sheet
    };

    explicit XlsxWriter(const Options& opts = {}, QObject* parent = nullptr);
    ~XlsxWriter() override;

    /// Open a new workbook at the given path.  Returns false on error.
    bool open(const QString& path);

    /// Write a complete table.  Handles sheet-splitting if needed.
    /// Returns false on error.
    bool writeTable(const TableData& table);

    /// Finalise and close the workbook.  Returns false on error.
    bool close();

    /// Path of the currently open workbook (empty if none).
    QString currentPath() const { return m_path; }

signals:
    void progress(int percent);
    void logMessage(const QString& msg, const QString& level);

private:
    // ── Format helpers ────────────────────────────────────────────────
    void  createFormats();
    bool  isNumeric(const QString& val) const;
    bool  isDate(const QString& val) const;
    double parseNumber(const QString& val) const;
    float inferColumnWidth(const TableData& t, int col, int sampleRows = 200) const;

    // ── Write helpers ─────────────────────────────────────────────────
    bool writeSingleSheet(const TableData& table, const QString& sheetName,
                          int startRow, int endRow);

    // ── Data ──────────────────────────────────────────────────────────
    lxw_workbook* m_wb = nullptr;
    QString       m_path;
    int           m_sheetCount = 0;
    Options       m_opts;

    // Cached formats
    lxw_format* m_titleFmt   = nullptr;
    lxw_format* m_headerFmt  = nullptr;
    lxw_format* m_evenRowFmt = nullptr;
    lxw_format* m_oddRowFmt  = nullptr;
    lxw_format* m_numFmt     = nullptr;
    lxw_format* m_dateFmt    = nullptr;
};
