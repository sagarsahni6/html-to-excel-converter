#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  PreviewWidget — QTableView for previewing parsed HTML tables      ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QWidget>
#include <QAbstractTableModel>

#include "core/TableModel.h"

class QTableView;
class QTabBar;
class QPushButton;

// ═══════════════════════════════════════════════════════════════════════
//  TablePreviewModel — QAbstractTableModel backed by TableData
// ═══════════════════════════════════════════════════════════════════════

class TablePreviewModel : public QAbstractTableModel {
    Q_OBJECT

public:
    explicit TablePreviewModel(QObject* parent = nullptr);

    void setTableData(const TableData* data, int maxRows = 1000);
    void clear();

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

private:
    const TableData* m_data = nullptr;
    int m_maxRows = 1000;
};

// ═══════════════════════════════════════════════════════════════════════
//  PreviewWidget — container with tab selector + table view
// ═══════════════════════════════════════════════════════════════════════

class PreviewWidget : public QWidget {
    Q_OBJECT

public:
    explicit PreviewWidget(QWidget* parent = nullptr);

    /// Set tables to preview. Takes non-owning pointers.
    void setTables(const QVector<TableData>* tables);

    /// Clear the preview.
    void clear();

    /// How many rows to show per table.
    void setMaxPreviewRows(int rows);

signals:
    void refreshRequested();

private slots:
    void onTabChanged(int index);

private:
    QTabBar*           m_tabBar  = nullptr;
    QTableView*        m_tableView = nullptr;
    QPushButton*       m_refreshBtn = nullptr;
    TablePreviewModel* m_model    = nullptr;

    const QVector<TableData>* m_tables = nullptr;
    int m_maxRows = 1000;
};
