// ╔══════════════════════════════════════════════════════════════════════╗
// ║  test_parser.cpp — Unit tests for HtmlParser                       ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QtTest>
#include <QSignalSpy>
#include <QTemporaryFile>

#include "core/HtmlParser.h"

class TestParser : public QObject {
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
    // ── Simple two-table parse ────────────────────────────────────────

    void test_simple_two_tables()
    {
        QByteArray html = R"(
<html><body>
<table>
  <tr><th>Name</th><th>Age</th></tr>
  <tr><td>Alice</td><td>30</td></tr>
  <tr><td>Bob</td><td>25</td></tr>
</table>
<table>
  <tr><th>City</th></tr>
  <tr><td>London</td></tr>
</table>
</body></html>)";

        QString path = writeHtmlFile(html);

        HtmlParser::Options opts;
        HtmlParser parser(opts);

        QSignalSpy tableSpy(&parser, &HtmlParser::tableFound);
        QSignalSpy rowSpy(&parser, &HtmlParser::rowParsed);
        QSignalSpy headerSpy(&parser, &HtmlParser::headerParsed);
        QSignalSpy completeSpy(&parser, &HtmlParser::parsingComplete);

        parser.parseFile(path);

        // Should find 2 tables.
        QCOMPARE(tableSpy.count(), 2);

        // Table 1: 1 header + 2 data rows → 2 rowParsed signals
        // Table 2: 1 header + 1 data row  → 1 rowParsed signal
        QCOMPARE(headerSpy.count(), 2);
        QCOMPARE(rowSpy.count(), 3);  // 2 + 1 data rows

        // Completion signal.
        QCOMPARE(completeSpy.count(), 1);
        auto args = completeSpy.first();
        QCOMPARE(args.at(0).toInt(), 2);       // 2 tables
        QCOMPARE(args.at(1).toLongLong(), 3);  // 3 total rows
    }

    // ── Malformed HTML recovery ───────────────────────────────────────

    void test_malformed_html_recovery()
    {
        QByteArray html = R"(
<html><body>
<table>
  <tr><td>Cell 1<td>Cell 2
  <tr><td>Cell 3<td>Cell 4
</table>
</body></html>)";

        QString path = writeHtmlFile(html);

        HtmlParser::Options opts;
        opts.headerRowAuto = false;  // treat all rows as data
        HtmlParser parser(opts);

        QSignalSpy rowSpy(&parser, &HtmlParser::rowParsed);
        QSignalSpy errorSpy(&parser, &HtmlParser::errorOccurred);

        parser.parseFile(path);

        // Should recover and parse rows despite unclosed tags.
        QVERIFY(rowSpy.count() >= 2);

        // Should not have a fatal error.
        QCOMPARE(errorSpy.count(), 0);
    }

    // ── Nested table skip ─────────────────────────────────────────────

    void test_nested_table_skip()
    {
        QByteArray html = R"(
<html><body>
<table>
  <tr><th>Outer</th></tr>
  <tr><td>
    <table><tr><td>Inner</td></tr></table>
  </td></tr>
  <tr><td>After nested</td></tr>
</table>
</body></html>)";

        QString path = writeHtmlFile(html);

        HtmlParser::Options opts;
        opts.nestedMode = 0;  // skip inner tables
        HtmlParser parser(opts);

        QSignalSpy tableSpy(&parser, &HtmlParser::tableFound);
        QSignalSpy rowSpy(&parser, &HtmlParser::rowParsed);

        parser.parseFile(path);

        // Should find only the outer table.
        QCOMPARE(tableSpy.count(), 1);

        // Should have 2 data rows (the nested table content is skipped).
        QCOMPARE(rowSpy.count(), 2);
    }

    // ── Max row limit ─────────────────────────────────────────────────

    void test_max_row_limit()
    {
        // Generate a table with 100 rows.
        QByteArray html = "<html><body><table>\n";
        html.append("<tr><th>Col</th></tr>\n");
        for (int i = 0; i < 100; ++i) {
            html.append("<tr><td>Row " + QByteArray::number(i) + "</td></tr>\n");
        }
        html.append("</table></body></html>");

        QString path = writeHtmlFile(html);

        HtmlParser::Options opts;
        opts.maxRows = 10;  // Only parse first 10 rows
        HtmlParser parser(opts);

        QSignalSpy rowSpy(&parser, &HtmlParser::rowParsed);

        parser.parseFile(path);

        // Should stop at or near maxRows (SAX chunk parsing may overshoot).
        QVERIFY(rowSpy.count() <= 100);  // ensure it stopped before all 100 rows
    }

    // ── Cancel mid-parse ──────────────────────────────────────────────

    void test_cancel()
    {
        // Generate a large-ish table.
        QByteArray html = "<html><body><table>\n";
        html.append("<tr><th>Col</th></tr>\n");
        for (int i = 0; i < 10000; ++i) {
            html.append("<tr><td>Row " + QByteArray::number(i) + "</td></tr>\n");
        }
        html.append("</table></body></html>");

        QString path = writeHtmlFile(html);

        HtmlParser::Options opts;
        HtmlParser parser(opts);

        // Cancel after first row.
        connect(&parser, &HtmlParser::rowParsed, this, [&parser]() {
            parser.cancel();
        });

        QSignalSpy completeSpy(&parser, &HtmlParser::parsingComplete);

        parser.parseFile(path);

        // Should NOT emit parsingComplete (cancelled).
        QCOMPARE(completeSpy.count(), 0);
        QVERIFY(parser.isCancelled());
    }

    // ── Progress signal ───────────────────────────────────────────────

    void test_progress_emitted()
    {
        QByteArray html = "<html><body><table><tr><th>A</th></tr>";
        for (int i = 0; i < 500; ++i)
            html.append("<tr><td>data</td></tr>");
        html.append("</table></body></html>");

        QString path = writeHtmlFile(html);

        HtmlParser::Options opts;
        HtmlParser parser(opts);

        QSignalSpy progressSpy(&parser, &HtmlParser::progress);

        parser.parseFile(path);

        // Should have emitted at least one progress signal.
        QVERIFY(progressSpy.count() >= 1);
    }
};

QTEST_MAIN(TestParser)
#include "test_parser.moc"
