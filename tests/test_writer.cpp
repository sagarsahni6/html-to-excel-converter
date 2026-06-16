// ╔══════════════════════════════════════════════════════════════════════╗
// ║  test_writer.cpp — Unit tests for XlsxWriter                       ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QtTest>
#include <QTemporaryFile>
#include <QFile>
#include <QFileInfo>

#include "core/XlsxWriter.h"
#include "core/TableModel.h"

class TestWriter : public QObject {
    Q_OBJECT

private slots:
    // ── Numeric detection ─────────────────────────────────────────────

    void test_xlsx_write_basic()
    {
        TableData td;
        td.tableIndex = 0;
        td.sheetName = QStringLiteral("TestSheet");
        td.headers = {QStringLiteral("Name"), QStringLiteral("Value")};
        td.appendRow({QStringLiteral("Alpha"), QStringLiteral("100")});
        td.appendRow({QStringLiteral("Beta"), QStringLiteral("200.5")});
        td.appendRow({QStringLiteral("Gamma"), QStringLiteral("text")});

        QString outPath = QDir::tempPath() + QStringLiteral("/test_basic.xlsx");

        XlsxWriter::Options opts;
        XlsxWriter writer(opts);

        QVERIFY(writer.open(outPath));
        QVERIFY(writer.writeTable(td));
        QVERIFY(writer.close());

        // Verify file was created and is non-empty.
        QFileInfo fi(outPath);
        QVERIFY(fi.exists());
        QVERIFY(fi.size() > 0);

        QFile::remove(outPath);
    }

    // ── Date detection ────────────────────────────────────────────────

    void test_xlsx_write_dates()
    {
        TableData td;
        td.tableIndex = 0;
        td.sheetName = QStringLiteral("Dates");
        td.headers = {QStringLiteral("Date"), QStringLiteral("Description")};
        td.appendRow({QStringLiteral("2024-01-15"), QStringLiteral("New Year")});
        td.appendRow({QStringLiteral("15/06/2024"), QStringLiteral("Mid Year")});
        td.appendRow({QStringLiteral("not-a-date"), QStringLiteral("Invalid")});

        QString outPath = QDir::tempPath() + QStringLiteral("/test_dates.xlsx");

        XlsxWriter::Options opts;
        XlsxWriter writer(opts);

        QVERIFY(writer.open(outPath));
        QVERIFY(writer.writeTable(td));
        QVERIFY(writer.close());

        QFileInfo fi(outPath);
        QVERIFY(fi.exists());
        QVERIFY(fi.size() > 0);

        QFile::remove(outPath);
    }

    // ── Sheet splitting ───────────────────────────────────────────────

    void test_xlsx_sheet_split()
    {
        // Create a table with 1500 rows and a limit of 500 per sheet.
        TableData td;
        td.tableIndex = 0;
        td.sheetName = QStringLiteral("BigTable");
        td.headers = {QStringLiteral("ID"), QStringLiteral("Data")};

        for (int i = 0; i < 1500; ++i) {
            td.appendRow({QString::number(i + 1),
                          QStringLiteral("Row data %1").arg(i + 1)});
        }

        QString outPath = QDir::tempPath() + QStringLiteral("/test_split.xlsx");

        XlsxWriter::Options opts;
        opts.perSheetLimit = 500;  // Force split into 3 sheets
        XlsxWriter writer(opts);

        QSignalSpy logSpy(&writer, &XlsxWriter::logMessage);

        QVERIFY(writer.open(outPath));
        QVERIFY(writer.writeTable(td));
        QVERIFY(writer.close());

        // Verify file created.
        QFileInfo fi(outPath);
        QVERIFY(fi.exists());
        QVERIFY(fi.size() > 0);

        // Verify that 3 sheets were written (check log messages).
        int sheetCount = 0;
        for (const auto& args : logSpy) {
            if (args.at(0).toString().startsWith(QStringLiteral("Sheet '")))
                sheetCount++;
        }
        QCOMPARE(sheetCount, 3);

        QFile::remove(outPath);
    }

    // ── Empty table ───────────────────────────────────────────────────

    void test_xlsx_empty_table()
    {
        TableData td;
        td.tableIndex = 0;
        td.sheetName = QStringLiteral("Empty");
        td.headers = {QStringLiteral("Col1")};
        // No rows.

        QString outPath = QDir::tempPath() + QStringLiteral("/test_empty.xlsx");

        XlsxWriter::Options opts;
        XlsxWriter writer(opts);

        QVERIFY(writer.open(outPath));
        QVERIFY(writer.writeTable(td));
        QVERIFY(writer.close());

        QVERIFY(QFileInfo::exists(outPath));
        QFile::remove(outPath);
    }

    // ── Multiple tables in one workbook ───────────────────────────────

    void test_xlsx_multiple_tables()
    {
        TableData t1;
        t1.tableIndex = 0;
        t1.sheetName = QStringLiteral("Sheet1");
        t1.headers = {QStringLiteral("A")};
        t1.appendRow({QStringLiteral("1")});

        TableData t2;
        t2.tableIndex = 1;
        t2.sheetName = QStringLiteral("Sheet2");
        t2.headers = {QStringLiteral("B")};
        t2.appendRow({QStringLiteral("2")});

        QString outPath = QDir::tempPath() + QStringLiteral("/test_multi.xlsx");

        XlsxWriter::Options opts;
        XlsxWriter writer(opts);

        QVERIFY(writer.open(outPath));
        QVERIFY(writer.writeTable(t1));
        QVERIFY(writer.writeTable(t2));
        QVERIFY(writer.close());

        QVERIFY(QFileInfo::exists(outPath));
        QFile::remove(outPath);
    }
};

QTEST_MAIN(TestWriter)
#include "test_writer.moc"
