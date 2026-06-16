// ╔══════════════════════════════════════════════════════════════════════╗
// ║  test_encoding.cpp — Unit tests for EncodingDetector               ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QtTest>
#include <QTemporaryFile>
#include <QTextStream>

#include "core/EncodingDetector.h"

class TestEncoding : public QObject {
    Q_OBJECT

private:
    // Helper: write raw bytes to a temp file and return its path.
    QString writeTempFile(const QByteArray& content)
    {
        auto* f = new QTemporaryFile(this);
        f->setAutoRemove(true);
        if (!f->open()) return {};
        f->write(content);
        f->flush();
        return f->fileName();
    }

private slots:
    // ── BOM Detection ─────────────────────────────────────────────────

    void test_utf8_bom()
    {
        QByteArray data;
        data.append('\xEF').append('\xBB').append('\xBF');
        data.append("<html><body>Hello</body></html>");
        QString path = writeTempFile(data);
        QCOMPARE(EncodingDetector::detect(path), QStringLiteral("UTF-8"));
    }

    void test_utf16le_bom()
    {
        QByteArray data;
        data.append('\xFF').append('\xFE');
        data.append("H\x00T\x00M\x00L\x00", 8);
        QString path = writeTempFile(data);
        QCOMPARE(EncodingDetector::detect(path), QStringLiteral("UTF-16LE"));
    }

    void test_utf16be_bom()
    {
        QByteArray data;
        data.append('\xFE').append('\xFF');
        data.append("\x00H\x00T\x00M\x00L", 8);
        QString path = writeTempFile(data);
        QCOMPARE(EncodingDetector::detect(path), QStringLiteral("UTF-16BE"));
    }

    // ── Meta Charset Detection ────────────────────────────────────────

    void test_meta_charset_html5()
    {
        QByteArray data = R"(<!DOCTYPE html>
<html><head><meta charset="UTF-8"></head><body></body></html>)";
        QString path = writeTempFile(data);
        QCOMPARE(EncodingDetector::detect(path), QStringLiteral("UTF-8"));
    }

    void test_meta_charset_content_type()
    {
        QByteArray data = R"(<!DOCTYPE html>
<html><head>
<meta http-equiv="Content-Type" content="text/html; charset=windows-1252">
</head><body></body></html>)";
        QString path = writeTempFile(data);
        QCOMPARE(EncodingDetector::detect(path), QStringLiteral("windows-1252"));
    }

    void test_meta_charset_latin1()
    {
        QByteArray data = R"(<html><head>
<meta charset="iso-8859-1">
</head><body></body></html>)";
        QString path = writeTempFile(data);
        QCOMPARE(EncodingDetector::detect(path), QStringLiteral("ISO-8859-1"));
    }

    // ── Heuristic Fallback ────────────────────────────────────────────

    void test_pure_ascii_detected_as_utf8()
    {
        QByteArray data = "<html><body>Hello World</body></html>";
        QString path = writeTempFile(data);
        QCOMPARE(EncodingDetector::detect(path), QStringLiteral("UTF-8"));
    }

    void test_valid_utf8_multibyte()
    {
        QByteArray data = "<html><body>";
        data.append("\xC3\xA9");  // é in UTF-8
        data.append("</body></html>");
        QString path = writeTempFile(data);
        QCOMPARE(EncodingDetector::detect(path), QStringLiteral("UTF-8"));
    }

    void test_invalid_utf8_fallback_to_latin1()
    {
        QByteArray data = "<html><body>";
        data.append('\xE9');  // é in Latin-1 (invalid UTF-8 lead)
        data.append("</body></html>");
        QString path = writeTempFile(data);
        QCOMPARE(EncodingDetector::detect(path), QStringLiteral("ISO-8859-1"));
    }

    // ── Edge Cases ────────────────────────────────────────────────────

    void test_nonexistent_file()
    {
        // Should return UTF-8 default for missing files.
        QCOMPARE(EncodingDetector::detect(QStringLiteral("/nonexistent/path.html")),
                 QStringLiteral("UTF-8"));
    }
};

QTEST_MAIN(TestEncoding)
#include "test_encoding.moc"
