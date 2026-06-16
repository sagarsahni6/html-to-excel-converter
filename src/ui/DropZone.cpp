// ╔══════════════════════════════════════════════════════════════════════╗
// ║  DropZone — implementation                                         ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include "ui/DropZone.h"
#include "utils/FileUtils.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QFileDialog>
#include <QFileInfo>

// ═══════════════════════════════════════════════════════════════════════
//  Construction
// ═══════════════════════════════════════════════════════════════════════

DropZone::DropZone(QWidget* parent)
    : QWidget(parent)
{
    setAcceptDrops(true);
    setMinimumHeight(160);
    setCursor(Qt::PointingHandCursor);

    // Layout
    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(8);

    m_iconLabel = new QLabel(QStringLiteral("[+]"), this);
    m_iconLabel->setAlignment(Qt::AlignCenter);
    m_iconLabel->setStyleSheet(QStringLiteral(
        "font-size: 32px; font-weight: 800; color: #A8A4FF; background: transparent;"));

    m_textLabel = new QLabel(tr("Drag & Drop HTML file here\nor click to Browse"), this);
    m_textLabel->setAlignment(Qt::AlignCenter);
    m_textLabel->setStyleSheet(QStringLiteral(
        "color: #AAAAB3; font-size: 14px; background: transparent; font-weight: 500;"));

    m_sizeLabel = new QLabel(this);
    m_sizeLabel->setAlignment(Qt::AlignCenter);
    m_sizeLabel->setStyleSheet(QStringLiteral(
        "color: #A78BFA; font-size: 11px; background: transparent;"));
    m_sizeLabel->hide();

    layout->addWidget(m_iconLabel);
    layout->addWidget(m_textLabel);
    layout->addWidget(m_sizeLabel);

    // Pulse animation for border
    m_pulseAnim = new QPropertyAnimation(this, "borderOpacity", this);
    m_pulseAnim->setDuration(1200);
    m_pulseAnim->setStartValue(0.3f);
    m_pulseAnim->setEndValue(0.9f);
    m_pulseAnim->setLoopCount(-1);  // infinite
    m_pulseAnim->setEasingCurve(QEasingCurve::InOutSine);
}

// ═══════════════════════════════════════════════════════════════════════
//  Public API
// ═══════════════════════════════════════════════════════════════════════

void DropZone::setFilePath(const QString& path)
{
    m_filePath = path;
    updateDisplay();
    emit fileDropped(path);
}

void DropZone::reset()
{
    m_filePath.clear();
    m_iconLabel->setText(QStringLiteral("[+]"));
    m_textLabel->setText(tr("Drag & Drop HTML file here\nor click to Browse"));
    m_textLabel->setStyleSheet(QStringLiteral(
        "color: #AAAAB3; font-size: 14px; background: transparent; font-weight: 500;"));
    m_sizeLabel->hide();
    update();
}

void DropZone::setBorderOpacity(float v)
{
    m_borderOpacity = v;
    update();
}

// ═══════════════════════════════════════════════════════════════════════
//  Paint — custom dashed border
// ═══════════════════════════════════════════════════════════════════════

void DropZone::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Background
    QColor bg(m_isDragOver ? QStringLiteral("#23262E") : QStringLiteral("#11131A"));
    QPainterPath path;
    path.addRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 12, 12);
    p.fillPath(path, bg);

    // Dashed border
    QColor borderColor(QStringLiteral("#6C63FF"));
    borderColor.setAlphaF(static_cast<qreal>(m_borderOpacity));
    QPen pen(borderColor);
    pen.setWidth(2);
    pen.setStyle(Qt::DashLine);
    pen.setDashPattern({6, 4});
    p.setPen(pen);
    p.drawRoundedRect(QRectF(rect()).adjusted(2, 2, -2, -2), 12, 12);
}

// ═══════════════════════════════════════════════════════════════════════
//  Drag & Drop Events
// ═══════════════════════════════════════════════════════════════════════

void DropZone::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls()) {
        const auto urls = event->mimeData()->urls();
        for (const auto& url : urls) {
            QString path = url.toLocalFile().toLower();
            if (path.endsWith(QStringLiteral(".html")) ||
                path.endsWith(QStringLiteral(".htm"))) {
                event->acceptProposedAction();
                m_isDragOver = true;
                startPulse();
                update();
                return;
            }
        }
    }
    event->ignore();
}

void DropZone::dragLeaveEvent(QDragLeaveEvent* /*event*/)
{
    m_isDragOver = false;
    stopPulse();
    update();
}

void DropZone::dragMoveEvent(QDragMoveEvent* event)
{
    if (m_isDragOver) {
        event->acceptProposedAction();
    }
}

void DropZone::dropEvent(QDropEvent* event)
{
    m_isDragOver = false;
    stopPulse();

    if (event->mimeData()->hasUrls()) {
        for (const auto& url : event->mimeData()->urls()) {
            QString path = url.toLocalFile();
            QString lower = path.toLower();
            if (lower.endsWith(QStringLiteral(".html")) ||
                lower.endsWith(QStringLiteral(".htm"))) {
                setFilePath(path);
                event->acceptProposedAction();
                return;
            }
        }
    }
    event->ignore();
}

void DropZone::browseForFile()
{
    QString path = QFileDialog::getOpenFileName(
        this, tr("Select HTML File"), QString(),
        tr("HTML Files (*.html *.htm);;All Files (*)"));

    if (!path.isEmpty()) {
        setFilePath(path);
    }
}

void DropZone::mousePressEvent(QMouseEvent* /*event*/)
{
    browseForFile();
}

// ═══════════════════════════════════════════════════════════════════════
//  Internal Helpers
// ═══════════════════════════════════════════════════════════════════════

void DropZone::updateDisplay()
{
    if (m_filePath.isEmpty()) {
        reset();
        return;
    }

    QFileInfo fi(m_filePath);
    m_iconLabel->setText(QStringLiteral("[ok]"));
    m_textLabel->setText(fi.fileName());
    m_textLabel->setStyleSheet(QStringLiteral(
        "color: #E5E4ED; font-size: 14px; background: transparent; font-weight: 600;"));
    m_sizeLabel->setText(FileUtils::formatSize(fi.size()));
    m_sizeLabel->show();
    update();
}

void DropZone::startPulse()
{
    if (m_pulseAnim->state() != QAbstractAnimation::Running)
        m_pulseAnim->start();
}

void DropZone::stopPulse()
{
    m_pulseAnim->stop();
    m_borderOpacity = 0.4f;
}
