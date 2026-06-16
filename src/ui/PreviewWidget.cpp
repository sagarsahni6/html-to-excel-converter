// ╔══════════════════════════════════════════════════════════════════════╗
// ║  PreviewWidget — implementation                                    ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include "ui/PreviewWidget.h"

#include <QTableView>
#include <QTabBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QLabel>

// ═══════════════════════════════════════════════════════════════════════
//  TablePreviewModel
// ═══════════════════════════════════════════════════════════════════════

TablePreviewModel::TablePreviewModel(QObject* parent)
    : QAbstractTableModel(parent)
{
}

void TablePreviewModel::setTableData(const TableData* data, int maxRows)
{
    beginResetModel();
    m_data = data;
    m_maxRows = maxRows;
    endResetModel();
}

void TablePreviewModel::clear()
{
    beginResetModel();
    m_data = nullptr;
    endResetModel();
}

int TablePreviewModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid() || !m_data) return 0;
    return qMin(m_data->rows.size(), m_maxRows);
}

int TablePreviewModel::columnCount(const QModelIndex& parent) const
{
    if (parent.isValid() || !m_data) return 0;
    return m_data->columnCount();
}

QVariant TablePreviewModel::data(const QModelIndex& index, int role) const
{
    if (!m_data || !index.isValid()) return {};

    if (role == Qt::DisplayRole || role == Qt::ToolTipRole) {
        int r = index.row();
        int c = index.column();
        if (r < m_data->rows.size() && c < m_data->rows[r].size())
            return m_data->rows[r][c];
        return {};
    }

    if (role == Qt::ForegroundRole) {
        return QColor(QStringLiteral("#E5E4ED"));
    }

    if (role == Qt::BackgroundRole) {
        return (index.row() % 2 == 0)
                   ? QColor(QStringLiteral("#11131A"))
                   : QColor(QStringLiteral("#171921"));
    }

    return {};
}

QVariant TablePreviewModel::headerData(int section, Qt::Orientation orientation,
                                        int role) const
{
    if (role != Qt::DisplayRole || !m_data) return {};

    if (orientation == Qt::Horizontal) {
        if (section < m_data->headers.size())
            return m_data->headers[section];
        return tr("Column %1").arg(section + 1);
    }
    return section + 1;
}

// ═══════════════════════════════════════════════════════════════════════
//  PreviewWidget
// ═══════════════════════════════════════════════════════════════════════

PreviewWidget::PreviewWidget(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    // Header
    auto* header = new QHBoxLayout();
    auto* titleLabel = new QLabel(QStringLiteral(":: Table Preview"), this);
    titleLabel->setStyleSheet(QStringLiteral(
        "color: #A88CFB; font-size: 12px; font-weight: 600; background: transparent;"));

    m_refreshBtn = new QPushButton(QStringLiteral("Refresh"), this);
    m_refreshBtn->setFixedHeight(24);
    m_refreshBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; color: #AAAAB3; font-size: 10px; "
        "border: 1px solid #46484F; border-radius: 4px; padding: 2px 10px; }"
        "QPushButton:hover { color: #E5E4ED; border-color: #6C63FF; }"));
    connect(m_refreshBtn, &QPushButton::clicked, this, &PreviewWidget::refreshRequested);

    header->addWidget(titleLabel);
    header->addStretch();
    header->addWidget(m_refreshBtn);
    layout->addLayout(header);

    // Tab bar for multiple tables
    m_tabBar = new QTabBar(this);
    m_tabBar->setExpanding(false);
    connect(m_tabBar, &QTabBar::currentChanged, this, &PreviewWidget::onTabChanged);
    layout->addWidget(m_tabBar);

    // Table view
    m_model = new TablePreviewModel(this);
    m_tableView = new QTableView(this);
    m_tableView->setModel(m_model);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->setSortingEnabled(true);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->verticalHeader()->setDefaultSectionSize(24);
    m_tableView->verticalHeader()->hide();

    layout->addWidget(m_tableView);
}

void PreviewWidget::setTables(const QVector<TableData>* tables)
{
    m_tables = tables;

    // Update tab bar.
    while (m_tabBar->count() > 0)
        m_tabBar->removeTab(0);

    if (!tables || tables->isEmpty()) {
        m_model->clear();
        return;
    }

    for (int i = 0; i < tables->size(); ++i) {
        QString label = (*tables)[i].sheetName.isEmpty()
                            ? tr("Table %1").arg(i + 1)
                            : (*tables)[i].sheetName;
        label += tr(" (%1 rows)").arg((*tables)[i].rows.size());
        m_tabBar->addTab(label);
    }

    // Show first table.
    m_tabBar->setCurrentIndex(0);
    onTabChanged(0);
}

void PreviewWidget::clear()
{
    m_tables = nullptr;
    while (m_tabBar->count() > 0)
        m_tabBar->removeTab(0);
    m_model->clear();
}

void PreviewWidget::setMaxPreviewRows(int rows)
{
    m_maxRows = rows;
    // Re-trigger display if we have data.
    if (m_tables && m_tabBar->currentIndex() >= 0)
        onTabChanged(m_tabBar->currentIndex());
}

void PreviewWidget::onTabChanged(int index)
{
    if (!m_tables || index < 0 || index >= m_tables->size()) {
        m_model->clear();
        return;
    }
    m_model->setTableData(&(*m_tables)[index], m_maxRows);
}
