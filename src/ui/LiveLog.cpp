// =====================================================================
//  LiveLog -- implementation (v2: search, filter, export)
// =====================================================================

#include "ui/LiveLog.h"

#include <QPlainTextEdit>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollBar>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>

static QString makeFilterBtnStyle(bool active)
{
    if (active) {
        return QStringLiteral(
            "QPushButton { background: #4F319C; color: #E5E4ED; font-size: 10px; "
            "border: 1px solid #6C63FF; border-radius: 4px; padding: 2px 8px; font-weight: 700; }"
            "QPushButton:hover { background: #6C63FF; }");
    }
    return QStringLiteral(
        "QPushButton { background: transparent; color: #AAAAB3; font-size: 10px; "
        "border: 1px solid #46484F; border-radius: 4px; padding: 2px 8px; }"
        "QPushButton:hover { color: #E5E4ED; border-color: #74757D; }");
}

LiveLog::LiveLog(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    // Header with title and controls
    auto* header = new QHBoxLayout();
    header->setSpacing(6);
    auto* titleLabel = new QLabel(QStringLiteral(":: Log Output"), this);
    titleLabel->setStyleSheet(QStringLiteral(
        "color: #A88CFB; font-size: 11px; font-weight: 600; background: transparent;"));

    // Filter buttons
    m_btnAll = new QPushButton(QStringLiteral("All"), this);
    m_btnAll->setFixedHeight(22);
    connect(m_btnAll, &QPushButton::clicked, this, &LiveLog::filterAll);

    m_btnInfo = new QPushButton(QStringLiteral("Info"), this);
    m_btnInfo->setFixedHeight(22);
    connect(m_btnInfo, &QPushButton::clicked, this, &LiveLog::filterInfo);

    m_btnWarn = new QPushButton(QStringLiteral("Warn"), this);
    m_btnWarn->setFixedHeight(22);
    connect(m_btnWarn, &QPushButton::clicked, this, &LiveLog::filterWarn);

    m_btnError = new QPushButton(QStringLiteral("Error"), this);
    m_btnError->setFixedHeight(22);
    connect(m_btnError, &QPushButton::clicked, this, &LiveLog::filterError);

    setActiveFilter(m_btnAll);

    m_scrollBtn = new QPushButton(QStringLiteral("|| Pause"), this);
    m_scrollBtn->setFixedHeight(22);
    m_scrollBtn->setStyleSheet(makeFilterBtnStyle(false));
    connect(m_scrollBtn, &QPushButton::clicked, this, &LiveLog::toggleAutoScroll);

    m_btnExport = new QPushButton(QStringLiteral("Save"), this);
    m_btnExport->setFixedHeight(22);
    m_btnExport->setStyleSheet(makeFilterBtnStyle(false));
    connect(m_btnExport, &QPushButton::clicked, this, &LiveLog::exportLog);

    header->addWidget(titleLabel);
    header->addStretch();
    header->addWidget(m_btnAll);
    header->addWidget(m_btnInfo);
    header->addWidget(m_btnWarn);
    header->addWidget(m_btnError);
    header->addWidget(m_scrollBtn);
    header->addWidget(m_btnExport);
    layout->addLayout(header);

    // Search bar
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("Search log..."));
    m_searchEdit->setFixedHeight(28);
    m_searchEdit->setClearButtonEnabled(true);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &LiveLog::onSearchChanged);
    layout->addWidget(m_searchEdit);

    // Log text area
    m_logEdit = new QPlainTextEdit(this);
    m_logEdit->setObjectName(QStringLiteral("logWidget"));
    m_logEdit->setReadOnly(true);
    m_logEdit->setMaximumBlockCount(MAX_LINES);
    m_logEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
    layout->addWidget(m_logEdit);
}

void LiveLog::appendMessage(const QString& timestamp, const QString& level,
                            const QString& message)
{
    // Determine colour based on level.
    QString colour;
    if (level == QStringLiteral("info"))
        colour = QStringLiteral("#5BF083");   // tertiary (success green)
    else if (level == QStringLiteral("warn"))
        colour = QStringLiteral("#F59E0B");   // warning amber
    else if (level == QStringLiteral("error"))
        colour = QStringLiteral("#FF6E84");   // error red
    else
        colour = QStringLiteral("#AAAAB3");   // dim

    // Format: [HH:mm:ss] LEVEL  message
    QString html = QStringLiteral(
        "<span style='color:#74757D'>[%1]</span> "
        "<span style='color:%2; font-weight:600'>%3</span>  "
        "<span style='color:#E5E4ED'>%4</span>")
            .arg(timestamp, colour, level.toUpper(), message.toHtmlEscaped());

    // Store entry for filtering
    LogEntry entry;
    entry.timestamp = timestamp;
    entry.level     = level;
    entry.message   = message;
    entry.html      = html;
    m_entries.append(entry);

    // Check if this entry matches the current filter
    bool matchesFilter = m_activeFilter.isEmpty() || level == m_activeFilter;
    bool matchesSearch = m_searchText.isEmpty() ||
                         message.contains(m_searchText, Qt::CaseInsensitive);

    if (matchesFilter && matchesSearch) {
        m_logEdit->appendHtml(html);
        m_lineCount++;
    }

    // Auto-scroll
    if (m_autoScroll) {
        QScrollBar* sb = m_logEdit->verticalScrollBar();
        sb->setValue(sb->maximum());
    }
}

void LiveLog::clear()
{
    m_logEdit->clear();
    m_entries.clear();
    m_lineCount = 0;
}

void LiveLog::toggleAutoScroll()
{
    m_autoScroll = !m_autoScroll;
    m_scrollBtn->setText(m_autoScroll ? QStringLiteral("|| Pause")
                                      : QStringLiteral("> Resume"));
}

void LiveLog::setActiveFilter(QPushButton* btn)
{
    m_btnAll->setStyleSheet(makeFilterBtnStyle(btn == m_btnAll));
    m_btnInfo->setStyleSheet(makeFilterBtnStyle(btn == m_btnInfo));
    m_btnWarn->setStyleSheet(makeFilterBtnStyle(btn == m_btnWarn));
    m_btnError->setStyleSheet(makeFilterBtnStyle(btn == m_btnError));
}

void LiveLog::filterAll()
{
    m_activeFilter.clear();
    setActiveFilter(m_btnAll);
    rebuildDisplay();
}

void LiveLog::filterInfo()
{
    m_activeFilter = QStringLiteral("info");
    setActiveFilter(m_btnInfo);
    rebuildDisplay();
}

void LiveLog::filterWarn()
{
    m_activeFilter = QStringLiteral("warn");
    setActiveFilter(m_btnWarn);
    rebuildDisplay();
}

void LiveLog::filterError()
{
    m_activeFilter = QStringLiteral("error");
    setActiveFilter(m_btnError);
    rebuildDisplay();
}

void LiveLog::onSearchChanged(const QString& text)
{
    m_searchText = text;
    rebuildDisplay();
}

void LiveLog::rebuildDisplay()
{
    m_logEdit->clear();
    m_lineCount = 0;

    for (const auto& entry : m_entries) {
        bool matchesFilter = m_activeFilter.isEmpty() || entry.level == m_activeFilter;
        bool matchesSearch = m_searchText.isEmpty() ||
                             entry.message.contains(m_searchText, Qt::CaseInsensitive);

        if (matchesFilter && matchesSearch) {
            m_logEdit->appendHtml(entry.html);
            m_lineCount++;
        }
    }

    if (m_autoScroll) {
        QScrollBar* sb = m_logEdit->verticalScrollBar();
        sb->setValue(sb->maximum());
    }
}

void LiveLog::exportLog()
{
    QString path = QFileDialog::getSaveFileName(
        this, tr("Export Log"), QStringLiteral("conversion_log.txt"),
        tr("Text Files (*.txt);;All Files (*)"));

    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;

    QTextStream out(&file);
    for (const auto& entry : m_entries) {
        out << "[" << entry.timestamp << "] "
            << entry.level.toUpper() << "  "
            << entry.message << "\n";
    }
    file.close();
}

void LiveLog::trimToMaxLines()
{
    // QPlainTextEdit::setMaximumBlockCount handles this automatically.
}
