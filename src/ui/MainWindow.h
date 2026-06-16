#pragma once
// =====================================================================
//  MainWindow -- central application window (v2: redesigned)
// =====================================================================

#include <QMainWindow>
#include <QVector>

#include "core/TableModel.h"

class QSplitter;
class QLabel;
class QPushButton;
class QStatusBar;
class ConversionJob;
class DropZone;
class ProgressPanel;
class LiveLog;
class SettingsPanel;
class PreviewWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
    Q_DISABLE_COPY(MainWindow)

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    // Custom frameless window support
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

#ifdef Q_OS_WIN
    // Native resize support via WM_NCHITTEST
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;
#endif

private slots:
    // -- File handling --
    void onFileDropped(const QString& path);

    // -- Conversion control --
    void startConversion();
    void cancelConversion();
    void onConversionProgress(int pct);
    void onConversionStatus(const QString& msg, const QString& level);
    void onConversionDone(int tables, long long rows, const QString& outPath, double elapsed);
    void onConversionFailed(const QString& reason);
    void onTableDiscovered(int idx, int estRows);

    // -- UI actions --
    void openOutputFile();

private:
    void buildUI();
    void buildTitleBar();
    void buildSidebar();
    void buildMainArea();
    void buildPreviewPane();
    void updateStatusBar();
    void setConvertingState(bool converting);
    void setupShortcuts();

    // -- Title bar widgets --
    QWidget*    m_titleBar     = nullptr;
    QLabel*     m_titleLabel   = nullptr;
    QPushButton* m_btnMinimize = nullptr;
    QPushButton* m_btnMaximize = nullptr;
    QPushButton* m_btnClose    = nullptr;

    // -- Layout --
    QSplitter*  m_splitter     = nullptr;

    // -- Sidebar --
    SettingsPanel* m_settings   = nullptr;
    QPushButton*   m_btnConvert = nullptr;
    QPushButton*   m_btnCancel  = nullptr;
    QPushButton*   m_btnOpen    = nullptr;

    // -- Main area --
    DropZone*      m_dropZone      = nullptr;
    ProgressPanel* m_progressPanel = nullptr;
    LiveLog*       m_liveLog       = nullptr;

    // -- Preview --
    PreviewWidget* m_preview = nullptr;

    // -- Status bar --
    QLabel* m_statusLabel = nullptr;

    // -- State --
    QString              m_inputPath;
    QString              m_outputPath;
    ConversionJob*       m_job = nullptr;
    QVector<TableData>   m_tables;
    int                  m_tablesFound = 0;
    long long            m_totalRows   = 0;

    // -- Frameless drag --
    QPoint  m_dragPos;
    bool    m_dragging = false;
};
