// ╔══════════════════════════════════════════════════════════════════════╗
// ║  ProgressPanel — implementation                                    ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include "ui/ProgressPanel.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <cmath>

static constexpr int BAR_HEIGHT   = 8;
static constexpr int BAR_RADIUS   = 4;
static constexpr float LERP_SPEED = 0.08f;   // smoothing factor per tick
static constexpr int TICK_MS      = 16;       // ~60 fps

ProgressPanel::ProgressPanel(QWidget* parent)
    : QWidget(parent)
{
    setMinimumHeight(80);
    setMaximumHeight(100);

    // Labels above the bar
    auto* hbox = new QHBoxLayout();
    hbox->setContentsMargins(0, 0, 0, 4);

    m_percentLabel = new QLabel(QStringLiteral("0%"), this);
    m_percentLabel->setStyleSheet(QStringLiteral(
        "color: #E2E8F0; font-size: 14px; font-weight: 700; background: transparent;"));

    m_timeLabel = new QLabel(QStringLiteral("Time: 00:00"), this);
    m_timeLabel->setStyleSheet(QStringLiteral(
        "color: #AAAAB3; font-size: 11px; background: transparent; font-family: 'JetBrains Mono', 'Consolas', monospace;"));
    m_timeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    hbox->addWidget(m_percentLabel);
    hbox->addStretch();
    hbox->addWidget(m_timeLabel);

    auto* vbox = new QVBoxLayout(this);
    vbox->setContentsMargins(0, 8, 0, 8);
    vbox->addLayout(hbox);
    vbox->addStretch();  // space for painted bar

    // Animation timer
    connect(&m_timer, &QTimer::timeout, this, &ProgressPanel::animationTick);
}

void ProgressPanel::setProgress(int percent)
{
    m_targetValue = static_cast<float>(qBound(0, percent, 100));
    m_indeterminate = false;

    if (!m_timer.isActive()) {
        m_elapsed.start();
        m_timer.start(TICK_MS);
    }
}

void ProgressPanel::reset()
{
    m_timer.stop();
    m_targetValue   = 0.0f;
    m_displayValue  = 0.0f;
    m_indeterminate = false;
    m_shimmerPhase  = 0.0f;
    m_percentLabel->setText(QStringLiteral("0%"));
    m_timeLabel->setText(QStringLiteral("Time: 00:00"));
    update();
}

void ProgressPanel::setIndeterminate(bool on)
{
    m_indeterminate = on;
    if (on && !m_timer.isActive()) {
        m_elapsed.start();
        m_timer.start(TICK_MS);
    }
    if (!on && m_targetValue == 0.0f) {
        m_timer.stop();
    }
}

void ProgressPanel::animationTick()
{
    // Smooth lerp toward target.
    float diff = m_targetValue - m_displayValue;
    if (std::fabs(diff) < 0.1f) {
        m_displayValue = m_targetValue;
    } else {
        m_displayValue += diff * LERP_SPEED;
    }

    // Shimmer phase for indeterminate mode.
    m_shimmerPhase += 0.02f;
    if (m_shimmerPhase > 1.0f) m_shimmerPhase -= 1.0f;

    // Update labels.
    m_percentLabel->setText(QString::number(static_cast<int>(m_displayValue)) + QStringLiteral("%"));

    qint64 secs = m_elapsed.elapsed() / 1000;
    int minutes = static_cast<int>(secs / 60);
    int seconds = static_cast<int>(secs % 60);
    m_timeLabel->setText(QStringLiteral("Time: %1:%2")
                             .arg(minutes, 2, 10, QLatin1Char('0'))
                             .arg(seconds, 2, 10, QLatin1Char('0')));

    // Stop timer when we've reached target and it's not indeterminate.
    if (!m_indeterminate && m_displayValue >= m_targetValue - 0.1f
        && m_targetValue >= 99.9f) {
        m_timer.stop();
    }

    update();
}

void ProgressPanel::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Bar geometry — bottom portion of the widget.
    int barY = height() - BAR_HEIGHT - 12;
    QRectF barRect(0, barY, width(), BAR_HEIGHT);

    // Background track
    QPainterPath trackPath;
    trackPath.addRoundedRect(barRect, BAR_RADIUS, BAR_RADIUS);
    p.fillPath(trackPath, QColor(QStringLiteral("#252840")));

    if (m_indeterminate) {
        // Shimmer effect — a moving gradient band.
        float bandWidth = static_cast<float>(width()) * 0.3f;
        float x = m_shimmerPhase * (static_cast<float>(width()) + bandWidth) - bandWidth;

        QLinearGradient grad(x, 0, x + bandWidth, 0);
        grad.setColorAt(0.0, QColor(0x6C, 0x63, 0xFF, 0));
        grad.setColorAt(0.5, QColor(0x6C, 0x63, 0xFF, 200));
        grad.setColorAt(1.0, QColor(0x6C, 0x63, 0xFF, 0));

        p.setClipPath(trackPath);
        p.fillRect(barRect, grad);
        p.setClipping(false);
    } else if (m_displayValue > 0.0f) {
        // Filled portion.
        float fraction = m_displayValue / 100.0f;
        QRectF fillRect(barRect.x(), barRect.y(),
                        barRect.width() * static_cast<qreal>(fraction),
                        barRect.height());

        // Colour transition: accent → success at 100%.
        QColor fillColor;
        if (m_displayValue >= 99.5f) {
            fillColor = QColor(QStringLiteral("#22C55E"));  // Success green
        } else {
            // Interpolate between accent and a brighter shade.
            int r = static_cast<int>(0x6C + (0x22 - 0x6C) * fraction);
            int g = static_cast<int>(0x63 + (0xC5 - 0x63) * fraction);
            int b = static_cast<int>(0xFF + (0x5E - 0xFF) * fraction);
            fillColor = QColor(qBound(0, r, 255), qBound(0, g, 255), qBound(0, b, 255));
        }

        QPainterPath fillPath;
        fillPath.addRoundedRect(fillRect, BAR_RADIUS, BAR_RADIUS);

        // Clip to the track shape so fill ends match the rounded track.
        p.setClipPath(trackPath);
        p.fillPath(fillPath, fillColor);

        // Subtle glow overlay.
        QLinearGradient glowGrad(fillRect.topLeft(), fillRect.bottomLeft());
        glowGrad.setColorAt(0.0, QColor(255, 255, 255, 40));
        glowGrad.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.fillRect(fillRect, glowGrad);

        p.setClipping(false);
    }
}
