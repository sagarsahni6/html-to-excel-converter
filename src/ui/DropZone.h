#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  DropZone — drag-and-drop file target widget                       ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QWidget>
#include <QString>
#include <QTimer>
#include <QPropertyAnimation>

class QLabel;

class DropZone : public QWidget {
    Q_OBJECT
    Q_PROPERTY(float borderOpacity READ borderOpacity WRITE setBorderOpacity)

public:
    explicit DropZone(QWidget* parent = nullptr);

    /// Current file path (empty if none dropped).
    QString filePath() const { return m_filePath; }

    /// Set file path programmatically (e.g. from browse dialog).
    void setFilePath(const QString& path);

    /// Reset to "drop a file" state.
    void reset();

    /// Open file browse dialog.
    void browseForFile();

    float borderOpacity() const { return m_borderOpacity; }
    void  setBorderOpacity(float v);

signals:
    void fileDropped(const QString& path);

protected:
    void paintEvent(QPaintEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void updateDisplay();
    void startPulse();
    void stopPulse();

    QString  m_filePath;
    QLabel*  m_iconLabel   = nullptr;
    QLabel*  m_textLabel   = nullptr;
    QLabel*  m_sizeLabel   = nullptr;

    float    m_borderOpacity = 0.4f;
    bool     m_isDragOver    = false;
    QPropertyAnimation* m_pulseAnim = nullptr;
};
