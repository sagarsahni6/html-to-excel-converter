// ╔══════════════════════════════════════════════════════════════════════╗
// ║  main.cpp — Application entry point                                ║
// ║  Sprint 1 — Foundation                                             ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QApplication>
#include <QFontDatabase>
#include <QDir>

#include "ui/MainWindow.h"
#include "ui/StyleSheet.h"

int main(int argc, char* argv[])
{
    // High-DPI support (Qt 6 enables this by default, but be explicit).
    QApplication app(argc, argv);

    // Application metadata for QSettings.
    app.setOrganizationName(QStringLiteral("Calclabz"));
    app.setApplicationName(QStringLiteral("html2xlsx"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));

    // ── Load bundled fonts ────────────────────────────────────────────
    // Try to load from the resources; if not available, system fonts apply.
    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/Inter-Regular.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/Inter-Bold.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/JetBrainsMono-Regular.ttf"));

    // ── Apply dark stylesheet ─────────────────────────────────────────
    app.setStyleSheet(Theme::darkStyleSheet());

    // ── Show main window ──────────────────────────────────────────────
    MainWindow mainWindow;
    mainWindow.show();

    return app.exec();
}
