// ╔══════════════════════════════════════════════════════════════════════╗
// ║  Logger — implementation                                           ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include "utils/Logger.h"

#include <QMutexLocker>

Logger& Logger::instance()
{
    static Logger s_instance;
    return s_instance;
}

Logger::Logger()
    : QObject(nullptr)
{
}

void Logger::log(Level level, const QString& msg)
{
    QMutexLocker lock(&m_mutex);

    QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
    QString lvl = levelToString(level);

    emit messageLogged(ts, lvl, msg);
}

QString Logger::levelToString(Level level)
{
    switch (level) {
    case Debug: return QStringLiteral("debug");
    case Info:  return QStringLiteral("info");
    case Warn:  return QStringLiteral("warn");
    case Error: return QStringLiteral("error");
    }
    return QStringLiteral("info");
}
