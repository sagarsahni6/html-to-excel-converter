#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  ConversionJob — QRunnable worker that orchestrates parse → write  ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QObject>
#include <QRunnable>
#include <QString>
#include <QElapsedTimer>
#include <atomic>

class HtmlParser;
class XlsxWriter;
struct TableData;

class ConversionJob : public QObject, public QRunnable {
    Q_OBJECT
    Q_DISABLE_COPY(ConversionJob)

public:
    /// Full conversion configuration.
    struct Config {
        QString  inputPath;
        QString  outputPath;
        size_t   maxRows         = 1'000'000;
        size_t   perSheetLimit   = 500'000;
        QString  encoding        = QStringLiteral("auto");
        bool     autoHeader      = true;
        bool     typeDetection   = true;
        bool     autoColWidth    = true;
        bool     freezeHeader    = true;
        bool     addFilter       = true;
        int      nestedMode      = 0;   // 0=skip, 1=flatten, 2=separate
    };

    explicit ConversionJob(const Config& cfg, QObject* parent = nullptr);
    ~ConversionJob() override = default;

    /// QRunnable entry point — runs in QThreadPool.
    void run() override;

    /// Request graceful cancellation (thread-safe).
    void cancel();

    bool isCancelled() const { return m_cancelled.load(std::memory_order_acquire); }

signals:
    /// Overall progress (0–100).
    void progress(int pct);

    /// Status/log message with severity level.
    void statusMessage(const QString& msg, const QString& level);

    /// A new table was found during parsing.
    void tableDiscovered(int idx, int estRows);

    /// Conversion completed successfully.
    void done(int tables, long long rows, const QString& outPath, double elapsedSec);

    /// Conversion failed.
    void failed(const QString& reason);

private:
    Config            m_cfg;
    std::atomic<bool> m_cancelled{false};
};
