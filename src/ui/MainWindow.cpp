// =====================================================================
//  MainWindow -- implementation (v2: redesigned, all bugs fixed)
// =====================================================================

#include "ui/MainWindow.h"
#include "ui/DropZone.h"
#include "ui/ProgressPanel.h"
#include "ui/LiveLog.h"
#include "ui/SettingsPanel.h"
#include "ui/PreviewWidget.h"
#include "ui/StyleSheet.h"
#include "core/ConversionJob.h"
#include "utils/FileUtils.h"
#include "utils/Logger.h"

#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QPushButton>
#include <QLabel>
#include <QStatusBar>
#include <QThreadPool>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QCloseEvent>
#include <QMouseEvent>
#include <QSettings>
#include <QFileInfo>
#include <QFrame>
#include <QScrollArea>
#include <QLocale>
#include <QDateTime>
#include <QShortcut>
#include <QKeySequence>

#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#endif

// =====================================================================
//  Construction / Destruction
// =====================================================================

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("HTML to Excel Converter"));
    setMinimumSize(1100, 700);

    // Frameless window with native resize support
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setAttribute(Qt::WA_TranslucentBackground, false);

    buildUI();
    setupShortcuts();

    // One conversion at a time.
    QThreadPool::globalInstance()->setMaxThreadCount(1);

    // Restore window geometry.
    QSettings s(QStringLiteral("Calclabz"), QStringLiteral("html2xlsx"));
    restoreGeometry(s.value(QStringLiteral("windowGeometry")).toByteArray());

    // Connect logger to live log.
    connect(&Logger::instance(), &Logger::messageLogged,
            m_liveLog, &LiveLog::appendMessage, Qt::QueuedConnection);

#ifdef Q_OS_WIN
    // Enable shadow on frameless window via DWM
    HWND hwnd = reinterpret_cast<HWND>(winId());
    MARGINS margins = {1, 1, 1, 1};
    DwmExtendFrameIntoClientArea(hwnd, &margins);
#endif
}

MainWindow::~MainWindow()
{
    if (m_job) {
        m_job->cancel();
    }
}

// =====================================================================
//  Keyboard Shortcuts
// =====================================================================

void MainWindow::setupShortcuts()
{
    // Ctrl+O -- Browse for file
    auto* scOpen = new QShortcut(QKeySequence::Open, this);
    connect(scOpen, &QShortcut::activated, m_dropZone, &DropZone::browseForFile);

    // Ctrl+Enter -- Start conversion
    auto* scConvert = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), this);
    connect(scConvert, &QShortcut::activated, this, &MainWindow::startConversion);

    // Escape -- Cancel conversion
    auto* scCancel = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(scCancel, &QShortcut::activated, this, &MainWindow::cancelConversion);
}

// =====================================================================
//  UI Construction
// =====================================================================

void MainWindow::buildUI()
{
    auto* centralWidget = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Title bar
    buildTitleBar();
    mainLayout->addWidget(m_titleBar);

    // 2 px accent underline
    auto* accentLine = new QFrame(this);
    accentLine->setFixedHeight(2);
    accentLine->setStyleSheet(QStringLiteral("background-color: #6C63FF;"));
    mainLayout->addWidget(accentLine);

    // Three-column splitter
    m_splitter = new QSplitter(Qt::Horizontal, this);
    m_splitter->setHandleWidth(1);

    // Build each column
    auto* sidePanel = new QFrame(this);
    sidePanel->setObjectName(QStringLiteral("sidePanel"));
    buildSidebar();
    auto* sideLayout = new QVBoxLayout(sidePanel);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    sideLayout->addWidget(m_settings);

    // Action buttons at bottom of sidebar
    auto* btnLayout = new QVBoxLayout();
    btnLayout->setContentsMargins(12, 8, 12, 12);
    btnLayout->setSpacing(8);

    m_btnConvert = new QPushButton(QStringLiteral("  Convert"), this);
    m_btnConvert->setObjectName(QStringLiteral("btnConvert"));
    m_btnConvert->setEnabled(false);
    m_btnConvert->setToolTip(QStringLiteral("Start conversion (Ctrl+Enter)"));
    connect(m_btnConvert, &QPushButton::clicked, this, &MainWindow::startConversion);

    m_btnCancel = new QPushButton(QStringLiteral("  Cancel"), this);
    m_btnCancel->setObjectName(QStringLiteral("btnCancel"));
    m_btnCancel->setEnabled(false);
    m_btnCancel->setToolTip(QStringLiteral("Cancel conversion (Esc)"));
    connect(m_btnCancel, &QPushButton::clicked, this, &MainWindow::cancelConversion);

    m_btnOpen = new QPushButton(QStringLiteral("  Open Output"), this);
    m_btnOpen->setObjectName(QStringLiteral("btnSuccess"));
    m_btnOpen->setEnabled(false);
    connect(m_btnOpen, &QPushButton::clicked, this, &MainWindow::openOutputFile);

    btnLayout->addWidget(m_btnConvert);
    btnLayout->addWidget(m_btnCancel);
    btnLayout->addWidget(m_btnOpen);
    sideLayout->addLayout(btnLayout);

    m_splitter->addWidget(sidePanel);

    // Main area
    auto* mainPanel = new QFrame(this);
    mainPanel->setObjectName(QStringLiteral("mainPanel"));
    buildMainArea();
    auto* mainAreaLayout = new QVBoxLayout(mainPanel);
    mainAreaLayout->setContentsMargins(12, 12, 12, 12);
    mainAreaLayout->setSpacing(12);
    mainAreaLayout->addWidget(m_dropZone);
    mainAreaLayout->addWidget(m_progressPanel);
    mainAreaLayout->addWidget(m_liveLog, 1);

    m_splitter->addWidget(mainPanel);

    // Preview pane
    auto* previewPanel = new QFrame(this);
    previewPanel->setObjectName(QStringLiteral("previewPanel"));
    buildPreviewPane();
    auto* previewLayout = new QVBoxLayout(previewPanel);
    previewLayout->setContentsMargins(8, 8, 8, 8);
    previewLayout->addWidget(m_preview);

    m_splitter->addWidget(previewPanel);

    // Splitter proportions: sidebar=240, main=stretch, preview=300
    m_splitter->setSizes({240, 560, 300});
    m_splitter->setStretchFactor(0, 0);
    m_splitter->setStretchFactor(1, 1);
    m_splitter->setStretchFactor(2, 0);

    mainLayout->addWidget(m_splitter, 1);

    // Status bar
    m_statusLabel = new QLabel(QStringLiteral("Ready"), this);
    statusBar()->addPermanentWidget(m_statusLabel, 1);

    setCentralWidget(centralWidget);
}

void MainWindow::buildTitleBar()
{
    m_titleBar = new QWidget(this);
    m_titleBar->setFixedHeight(40);
    m_titleBar->setStyleSheet(QStringLiteral(
        "background-color: #11131A; border: none;"));

    auto* layout = new QHBoxLayout(m_titleBar);
    layout->setContentsMargins(16, 0, 8, 0);
    layout->setSpacing(8);

    // App icon (geometric diamond shape via text)
    auto* icon = new QLabel(QStringLiteral("<>"), m_titleBar);
    icon->setStyleSheet(QStringLiteral(
        "font-size: 16px; font-weight: 800; color: #A8A4FF; background: transparent;"));

    m_titleLabel = new QLabel(QStringLiteral("HTML to Excel Converter"), m_titleBar);
    m_titleLabel->setStyleSheet(QStringLiteral(
        "color: #E5E4ED; font-size: 14px; font-weight: 700; background: transparent;"));

    layout->addWidget(icon);
    layout->addWidget(m_titleLabel);
    layout->addStretch();

    // Window control buttons -- geometric shapes, no emojis
    auto makeBtn = [this](const QString& text, const QString& hoverColor) {
        auto* btn = new QPushButton(text, m_titleBar);
        btn->setFixedSize(36, 28);
        btn->setStyleSheet(QStringLiteral(
            "QPushButton { background: transparent; color: #74757D; font-size: 14px; "
            "border: none; border-radius: 4px; font-weight: 700; }"
            "QPushButton:hover { background: %1; color: #FFFFFF; }").arg(hoverColor));
        return btn;
    };

    m_btnMinimize = makeBtn(QStringLiteral("_"), QStringLiteral("#23262E"));
    m_btnMaximize = makeBtn(QStringLiteral("[ ]"), QStringLiteral("#23262E"));
    m_btnClose    = makeBtn(QStringLiteral("X"), QStringLiteral("#D73357"));

    connect(m_btnMinimize, &QPushButton::clicked, this, &QMainWindow::showMinimized);
    connect(m_btnMaximize, &QPushButton::clicked, this, [this]() {
        if (isMaximized()) showNormal(); else showMaximized();
    });
    connect(m_btnClose, &QPushButton::clicked, this, &QMainWindow::close);

    layout->addWidget(m_btnMinimize);
    layout->addWidget(m_btnMaximize);
    layout->addWidget(m_btnClose);
}

void MainWindow::buildSidebar()
{
    m_settings = new SettingsPanel(this);
}

void MainWindow::buildMainArea()
{
    m_dropZone      = new DropZone(this);
    m_progressPanel = new ProgressPanel(this);
    m_liveLog       = new LiveLog(this);

    connect(m_dropZone, &DropZone::fileDropped, this, &MainWindow::onFileDropped);
}

void MainWindow::buildPreviewPane()
{
    m_preview = new PreviewWidget(this);
}

// =====================================================================
//  File Handling
// =====================================================================

void MainWindow::onFileDropped(const QString& path)
{
    m_inputPath  = path;
    m_outputPath = FileUtils::defaultOutputPath(path);
    m_btnConvert->setEnabled(true);
    m_btnOpen->setEnabled(false);

    QFileInfo fi(path);
    m_statusLabel->setText(tr("File: %1  |  Size: %2")
                               .arg(fi.fileName(), FileUtils::formatSize(fi.size())));

    Logger::instance().info(tr("File loaded: %1 (%2)")
                                .arg(fi.fileName(), FileUtils::formatSize(fi.size())));
}

// =====================================================================
//  Conversion Control
// =====================================================================

void MainWindow::startConversion()
{
    if (m_inputPath.isEmpty()) return;

    // Save settings before converting.
    m_settings->saveSettings();

    // Build config from settings panel.
    ConversionJob::Config cfg;
    cfg.inputPath      = m_inputPath;
    cfg.outputPath     = m_outputPath;
    cfg.maxRows        = static_cast<size_t>(m_settings->maxRows());
    cfg.perSheetLimit  = static_cast<size_t>(m_settings->perSheetLimit());
    cfg.encoding       = m_settings->encoding();
    cfg.autoHeader     = m_settings->autoHeader();
    cfg.typeDetection  = m_settings->typeDetection();
    cfg.autoColWidth   = m_settings->autoColWidth();
    cfg.freezeHeader   = m_settings->freezeHeader();
    cfg.addFilter      = m_settings->addFilter();
    cfg.nestedMode     = m_settings->nestedMode();

    m_job = new ConversionJob(cfg, this);

    // Connect signals (Qt::QueuedConnection -- job runs in thread pool).
    connect(m_job, &ConversionJob::progress,
            this, &MainWindow::onConversionProgress, Qt::QueuedConnection);
    connect(m_job, &ConversionJob::statusMessage,
            this, &MainWindow::onConversionStatus, Qt::QueuedConnection);
    connect(m_job, &ConversionJob::done,
            this, &MainWindow::onConversionDone, Qt::QueuedConnection);
    connect(m_job, &ConversionJob::failed,
            this, &MainWindow::onConversionFailed, Qt::QueuedConnection);
    connect(m_job, &ConversionJob::tableDiscovered,
            this, &MainWindow::onTableDiscovered, Qt::QueuedConnection);

    setConvertingState(true);
    m_progressPanel->setIndeterminate(true);
    m_liveLog->clear();
    m_tables.clear();
    m_tablesFound = 0;
    m_totalRows   = 0;

    QThreadPool::globalInstance()->start(m_job);
}

void MainWindow::cancelConversion()
{
    if (m_job) {
        m_job->cancel();
        Logger::instance().warn(tr("Cancelling conversion..."));
    }
}

void MainWindow::onConversionProgress(int pct)
{
    m_progressPanel->setProgress(pct);
}

void MainWindow::onConversionStatus(const QString& msg, const QString& level)
{
    m_liveLog->appendMessage(
        QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz")),
        level, msg);
}

void MainWindow::onConversionDone(int tables, long long rows,
                                   const QString& outPath, double elapsed)
{
    m_totalRows = rows;
    m_tablesFound = tables;

    setConvertingState(false);
    m_btnOpen->setEnabled(true);
    m_outputPath = outPath;

    updateStatusBar();
    Logger::instance().info(tr("Done: %1 table(s), %2 row(s) in %3 s -> %4")
                                .arg(tables).arg(rows)
                                .arg(elapsed, 0, 'f', 1).arg(outPath));

    m_progressPanel->setProgress(100);
}

void MainWindow::onConversionFailed(const QString& reason)
{
    setConvertingState(false);
    m_progressPanel->reset();

    Logger::instance().error(tr("Conversion failed: %1").arg(reason));

    QMessageBox::warning(this, tr("Conversion Failed"), reason);
}

void MainWindow::onTableDiscovered(int idx, int /*estRows*/)
{
    m_tablesFound = idx + 1;
    updateStatusBar();
}

void MainWindow::openOutputFile()
{
    if (!m_outputPath.isEmpty()) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_outputPath));
    }
}

// =====================================================================
//  UI State
// =====================================================================

void MainWindow::setConvertingState(bool converting)
{
    m_btnConvert->setEnabled(!converting);
    m_btnCancel->setEnabled(converting);
    m_btnOpen->setEnabled(false);
    m_dropZone->setEnabled(!converting);
    m_settings->setEnabled(!converting);

    if (!converting && m_job) {
        m_job->deleteLater();   // BUG FIX: was m_job = nullptr (leak)
        m_job = nullptr;
    }
}

void MainWindow::updateStatusBar()
{
    QFileInfo fi(m_inputPath);
    m_statusLabel->setText(
        tr("Tables found: %1  |  Rows: %2  |  Size: %3")
            .arg(m_tablesFound)
            .arg(QLocale().toString(m_totalRows))
            .arg(FileUtils::formatSize(fi.size())));
}

// =====================================================================
//  Frameless Window Drag + Native Resize
// =====================================================================

#ifdef Q_OS_WIN
bool MainWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
    Q_UNUSED(eventType)
    MSG* msg = static_cast<MSG*>(message);

    if (msg->message == WM_NCHITTEST) {
        // Enable resize from edges
        const int borderWidth = 8;
        RECT winRect;
        GetWindowRect(msg->hwnd, &winRect);

        long x = GET_X_LPARAM(msg->lParam);
        long y = GET_Y_LPARAM(msg->lParam);

        bool left   = x >= winRect.left   && x < winRect.left   + borderWidth;
        bool right  = x <= winRect.right  && x > winRect.right  - borderWidth;
        bool top    = y >= winRect.top    && y < winRect.top    + borderWidth;
        bool bottom = y <= winRect.bottom && y > winRect.bottom - borderWidth;

        if (top && left)     { *result = HTTOPLEFT;     return true; }
        if (top && right)    { *result = HTTOPRIGHT;    return true; }
        if (bottom && left)  { *result = HTBOTTOMLEFT;  return true; }
        if (bottom && right) { *result = HTBOTTOMRIGHT; return true; }
        if (left)            { *result = HTLEFT;        return true; }
        if (right)           { *result = HTRIGHT;       return true; }
        if (top)             { *result = HTTOP;         return true; }
        if (bottom)          { *result = HTBOTTOM;      return true; }
    }

    return QMainWindow::nativeEvent(eventType, message, result);
}
#endif

void MainWindow::mousePressEvent(QMouseEvent* event)
{
    if (!event) return;
    if (event->button() == Qt::LeftButton && event->position().y() < 40) {
        m_dragging = true;
        m_dragPos = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragging) {
        move(event->globalPosition().toPoint() - m_dragPos);
        event->accept();
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    // Cancel any running job.
    if (m_job) {
        m_job->cancel();
    }

    // Persist window geometry and settings.
    QSettings s(QStringLiteral("Calclabz"), QStringLiteral("html2xlsx"));
    s.setValue(QStringLiteral("windowGeometry"), saveGeometry());
    m_settings->saveSettings();

    event->accept();
}
