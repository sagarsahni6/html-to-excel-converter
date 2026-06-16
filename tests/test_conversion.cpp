// ╔══════════════════════════════════════════════════════════════════════╗
// ║  test_conversion.cpp — Full roundtrip conversion tests             ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QtTest>
#include <QSignalSpy>
#include <QTemporaryFile>
#include <QFile>
#include <QFileInfo>
#include <QEventLoop>
#include <QTimer>
#include <QThreadPool>

#include "core/ConversionJob.h"

class TestConversion : public QObject {
    Q_OBJECT

private:
    QString writeHtmlFile(const QByteArray& html)
    {
        auto* f = new QTemporaryFile(this);
        f->setAutoRemove(true);
        if (!f->open()) return {};
        f->write(html);
        f->flush();
        return f->fileName();
    }

private slots:
    // ── Full roundtrip ────────────────────────────────────────────────

    void test_full_roundtrip()
    {
        QByteArray html = R"(
<html><body>
<table>
  <tr><th>Name</th><th>Age</th><th>Score</th></tr>
  <tr><td>Alice</td><td>30</td><td>95.5</td></tr>
  <tr><td>Bob</td><td>25</td><td>87.3</td></tr>
  <tr><td>Charlie</td><td>35</td><td>92.1</td></tr>
</table>
</body></html>)";

        QString inPath  = writeHtmlFile(html);
        QString outPath = QDir::tempPath() + QStringLiteral("/test_roundtrip.xlsx");

        ConversionJob::Config cfg;
        cfg.inputPath  = inPath;
        cfg.outputPath = outPath;

        ConversionJob job(cfg);

        QSignalSpy doneSpy(&job, &ConversionJob::done);
        QSignalSpy failSpy(&job, &ConversionJob::failed);

        // Run synchronously for test.
        job.run();

        QCOMPARE(failSpy.count(), 0);
        QCOMPARE(doneSpy.count(), 1);

        auto args = doneSpy.first();
        QCOMPARE(args.at(0).toInt(), 1);       // 1 table
        QCOMPARE(args.at(1).toLongLong(), 3);  // 3 rows

        // Verify output file exists.
        QVERIFY(QFileInfo::exists(outPath));
        QVERIFY(QFileInfo(outPath).size() > 0);

        QFile::remove(outPath);
    }

    // ── No tables found ───────────────────────────────────────────────

    void test_no_tables()
    {
        QByteArray html = "<html><body><p>No tables here</p></body></html>";
        QString inPath  = writeHtmlFile(html);
        QString outPath = QDir::tempPath() + QStringLiteral("/test_notables.xlsx");

        ConversionJob::Config cfg;
        cfg.inputPath  = inPath;
        cfg.outputPath = outPath;

        ConversionJob job(cfg);

        QSignalSpy failSpy(&job, &ConversionJob::failed);
        job.run();

        QCOMPARE(failSpy.count(), 1);
        QVERIFY(failSpy.first().at(0).toString().contains(QStringLiteral("No tables")));

        // No output file should exist.
        QVERIFY(!QFileInfo::exists(outPath));
    }

    // ── File not found ────────────────────────────────────────────────

    void test_file_not_found()
    {
        ConversionJob::Config cfg;
        cfg.inputPath  = QStringLiteral("/nonexistent/file.html");
        cfg.outputPath = QDir::tempPath() + QStringLiteral("/test_notfound.xlsx");

        ConversionJob job(cfg);

        QSignalSpy failSpy(&job, &ConversionJob::failed);
        job.run();

        QCOMPARE(failSpy.count(), 1);
        QVERIFY(failSpy.first().at(0).toString().contains(QStringLiteral("not found")));
    }

    // ── Cancel mid-conversion ─────────────────────────────────────────

    void test_cancel_mid_conversion()
    {
        // Generate a moderately large HTML.
        QByteArray html = "<html><body><table><tr><th>Col</th></tr>\n";
        for (int i = 0; i < 50000; ++i)
            html.append("<tr><td>Row " + QByteArray::number(i) + "</td></tr>\n");
        html.append("</table></body></html>");

        QString inPath  = writeHtmlFile(html);
        QString outPath = QDir::tempPath() + QStringLiteral("/test_cancel.xlsx");

        ConversionJob::Config cfg;
        cfg.inputPath  = inPath;
        cfg.outputPath = outPath;

        ConversionJob job(cfg);

        // Cancel after receiving first progress.
        connect(&job, &ConversionJob::progress, this, [&job](int pct) {
            if (pct > 5) job.cancel();
        });

        QSignalSpy failSpy(&job, &ConversionJob::failed);
        job.run();

        QCOMPARE(failSpy.count(), 1);
        QVERIFY(failSpy.first().at(0).toString().contains(QStringLiteral("Cancelled")));

        // Output file should be deleted after cancel.
        QVERIFY(!QFileInfo::exists(outPath));
    }

    // ── Large data performance check (smoke test) ─────────────────────

    void test_large_html_smoke()
    {
        // Generate ~5 MB of HTML.
        QByteArray html = "<html><body><table><tr><th>ID</th><th>Name</th><th>Value</th></tr>\n";
        for (int i = 0; i < 50000; ++i) {
            html.append("<tr><td>" + QByteArray::number(i) +
                        "</td><td>Name_" + QByteArray::number(i) +
                        "</td><td>" + QByteArray::number(i * 1.5, 'f', 2) +
                        "</td></tr>\n");
        }
        html.append("</table></body></html>");

        QString inPath  = writeHtmlFile(html);
        QString outPath = QDir::tempPath() + QStringLiteral("/test_large.xlsx");

        ConversionJob::Config cfg;
        cfg.inputPath  = inPath;
        cfg.outputPath = outPath;

        ConversionJob job(cfg);

        QSignalSpy doneSpy(&job, &ConversionJob::done);

        QElapsedTimer timer;
        timer.start();

        job.run();

        qint64 elapsed = timer.elapsed();

        QCOMPARE(doneSpy.count(), 1);
        QVERIFY(QFileInfo::exists(outPath));

        // Should complete in reasonable time (< 60 seconds for 50K rows).
        QVERIFY2(elapsed < 60000,
                 qPrintable(QStringLiteral("Took %1 ms for 50K rows").arg(elapsed)));

        QFile::remove(outPath);
    }
};

QTEST_MAIN(TestConversion)
#include "test_conversion.moc"
