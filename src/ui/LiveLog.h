#pragma once
// =====================================================================
//  LiveLog -- read-only log widget with colour-coded lines, filtering,
//             search, and export (v2: enhanced)
// =====================================================================

#include <QWidget>
#include <QVector>

class QPlainTextEdit;
class QPushButton;
class QLineEdit;

struct LogEntry {
    QString timestamp;
    QString level;
    QString message;
    QString html;
};

class LiveLog : public QWidget {
    Q_OBJECT

public:
    explicit LiveLog(QWidget* parent = nullptr);

    /// Append a colour-coded log line.
    void appendMessage(const QString& timestamp, const QString& level,
                       const QString& message);

    /// Clear all log content.
    void clear();

private slots:
    void toggleAutoScroll();
    void filterAll();
    void filterInfo();
    void filterWarn();
    void filterError();
    void onSearchChanged(const QString& text);
    void exportLog();

private:
    void rebuildDisplay();
    void trimToMaxLines();
    void setActiveFilter(QPushButton* btn);

    QPlainTextEdit* m_logEdit      = nullptr;
    QPushButton*    m_scrollBtn    = nullptr;
    QPushButton*    m_btnAll       = nullptr;
    QPushButton*    m_btnInfo      = nullptr;
    QPushButton*    m_btnWarn      = nullptr;
    QPushButton*    m_btnError     = nullptr;
    QPushButton*    m_btnExport    = nullptr;
    QLineEdit*      m_searchEdit   = nullptr;
    bool            m_autoScroll   = true;
    int             m_lineCount    = 0;
    QString         m_activeFilter;  // "", "info", "warn", "error"
    QString         m_searchText;

    QVector<LogEntry> m_entries;

    static constexpr int MAX_LINES = 10'000;
};
