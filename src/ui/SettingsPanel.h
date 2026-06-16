#pragma once
// ╔══════════════════════════════════════════════════════════════════════╗
// ║  SettingsPanel — sidebar options panel                             ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include <QWidget>
#include <QSettings>

class QSpinBox;
class QComboBox;
class QCheckBox;

class SettingsPanel : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPanel(QWidget* parent = nullptr);

    // ── Getters (read current UI values) ──────────────────────────────
    int     maxRows()       const;
    int     perSheetLimit() const;
    QString encoding()      const;
    bool    autoHeader()    const;
    bool    typeDetection() const;
    bool    autoColWidth()  const;
    bool    freezeHeader()  const;
    bool    addFilter()     const;
    int     nestedMode()    const;   // 0=skip, 1=flatten, 2=separate
    int     previewRows()   const;

    /// Load persisted settings from QSettings.
    void loadSettings();
    /// Save current values to QSettings.
    void saveSettings();

signals:
    void settingsChanged();

private:
    void buildUI();

    QSpinBox*  m_maxRowsSpin     = nullptr;
    QSpinBox*  m_perSheetSpin    = nullptr;
    QComboBox* m_encodingCombo   = nullptr;
    QCheckBox* m_autoHeaderCheck = nullptr;
    QCheckBox* m_typeDetectCheck = nullptr;
    QCheckBox* m_autoColCheck    = nullptr;
    QCheckBox* m_freezeCheck     = nullptr;
    QCheckBox* m_filterCheck     = nullptr;
    QComboBox* m_nestedCombo     = nullptr;
    QSpinBox*  m_previewSpin     = nullptr;
    QComboBox* m_themeCombo      = nullptr;
};
