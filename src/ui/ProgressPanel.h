#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  ProgressPanel — custom progress bar with animated lerp            ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QWidget>
#include <QTimer>
#include <QElapsedTimer>

class QLabel;

class ProgressPanel : public QWidget {
    Q_OBJECT

public:
    explicit ProgressPanel(QWidget* parent = nullptr);

    /// Set the target progress (0–100).
    void setProgress(int percent);

    /// Reset to 0% / idle state.
    void reset();

    /// Switch to indeterminate shimmer mode.
    void setIndeterminate(bool on);

    /// Current display progress (may lag behind target due to lerp).
    int currentProgress() const { return static_cast<int>(m_displayValue); }

protected:
    void paintEvent(QPaintEvent* event) override;

private slots:
    void animationTick();

private:
    QTimer        m_timer;
    QElapsedTimer m_elapsed;

    float  m_targetValue  = 0.0f;
    float  m_displayValue = 0.0f;
    bool   m_indeterminate = false;
    float  m_shimmerPhase  = 0.0f;

    QLabel* m_percentLabel = nullptr;
    QLabel* m_timeLabel    = nullptr;
};
