#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  Logger — thread-safe singleton logger with signal emission        ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QObject>
#include <QString>
#include <QMutex>
#include <QDateTime>

class Logger : public QObject {
    Q_OBJECT

public:
    /// Get the singleton instance.
    static Logger& instance();

    /// Log levels.
    enum Level { Debug, Info, Warn, Error };

    /// Log a message at the given level.
    void log(Level level, const QString& msg);

    /// Convenience helpers.
    void debug(const QString& msg) { log(Debug, msg); }
    void info(const QString& msg)  { log(Info, msg);  }
    void warn(const QString& msg)  { log(Warn, msg);  }
    void error(const QString& msg) { log(Error, msg); }

    /// Convert level enum to string tag.
    static QString levelToString(Level level);

signals:
    /// Emitted on every log call — connect to UI's live log widget.
    void messageLogged(const QString& timestamp, const QString& level,
                       const QString& message);

private:
    Logger();
    ~Logger() override = default;
    Q_DISABLE_COPY(Logger)

    QMutex m_mutex;
};
