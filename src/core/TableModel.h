#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  TableModel — lightweight in-memory table representation           ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QString>
#include <QStringList>
#include <QVector>

/// Holds the data for a single HTML <table> (or a part of one if split).
struct TableData {
    QStringList           headers;             ///< Column header names
    QVector<QStringList>  rows;                ///< Data rows (each row = list of cell strings)
    int                   tableIndex  = 0;     ///< 0-based index of the source table
    QString               sheetName;           ///< Excel sheet name (auto-generated)
    long long             estimatedTotalRows = 0;

    /// Append a data row (streaming — called during SAX parse).
    void appendRow(const QStringList& row) { rows.append(row); }

    /// Check if the row buffer has reached the given limit.
    bool isFull(size_t limit) const
    {
        return static_cast<size_t>(rows.size()) >= limit;
    }

    /// Column count (max of header width and widest data row).
    int columnCount() const
    {
        int cols = headers.size();
        for (const auto& row : rows)
            cols = qMax(cols, row.size());
        return cols;
    }

    /// Free all row data (call after writing to XLSX to reclaim memory).
    void clearRows()
    {
        rows.clear();
        rows.squeeze();   // release reserved capacity
    }
};
