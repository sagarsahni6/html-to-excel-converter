// ╔══════════════════════════════════════════════════════════════════════╗
// ║  SettingsPanel — implementation                                    ║
// ╚══════════════════════════════════════════════════════════════════════╝

#include "ui/SettingsPanel.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QSettings>

// ═══════════════════════════════════════════════════════════════════════
//  Construction
// ═══════════════════════════════════════════════════════════════════════

SettingsPanel::SettingsPanel(QWidget* parent)
    : QWidget(parent)
{
    buildUI();
    loadSettings();
}

void SettingsPanel::buildUI()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(6);

    // ── Title ─────────────────────────────────────────────────────────
    auto* title = new QLabel(QStringLiteral(":: Settings"), this);
    title->setObjectName(QStringLiteral("accentLabel"));
    title->setStyleSheet(QStringLiteral(
        "font-size: 15px; font-weight: 700; color: #A88CFB; background: transparent;"));
    layout->addWidget(title);
    layout->addSpacing(8);

    // Helper lambda for adding a labelled widget.
    auto addSetting = [&](const QString& label, QWidget* widget) {
        auto* lbl = new QLabel(label, this);
        lbl->setStyleSheet(QStringLiteral(
            "color: #AAAAB3; font-size: 11px; background: transparent; margin-top: 6px;"));
        layout->addWidget(lbl);
        layout->addWidget(widget);
    };

    // ── Max rows ──────────────────────────────────────────────────────
    m_maxRowsSpin = new QSpinBox(this);
    m_maxRowsSpin->setRange(1000, 10'000'000);
    m_maxRowsSpin->setSingleStep(100'000);
    m_maxRowsSpin->setValue(1'000'000);
    m_maxRowsSpin->setToolTip(tr("Hard row cap across all tables"));
    connect(m_maxRowsSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &SettingsPanel::settingsChanged);
    addSetting(tr("Max rows to import"), m_maxRowsSpin);

    // ── Per-sheet limit ───────────────────────────────────────────────
    m_perSheetSpin = new QSpinBox(this);
    m_perSheetSpin->setRange(10'000, 1'048'576);
    m_perSheetSpin->setSingleStep(100'000);
    m_perSheetSpin->setValue(500'000);
    m_perSheetSpin->setToolTip(tr("Split tables into parts above this"));
    connect(m_perSheetSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &SettingsPanel::settingsChanged);
    addSetting(tr("Per-sheet row limit"), m_perSheetSpin);

    // ── Encoding ──────────────────────────────────────────────────────
    m_encodingCombo = new QComboBox(this);
    m_encodingCombo->addItems({
        tr("Auto-detect"), QStringLiteral("UTF-8"), QStringLiteral("UTF-16"),
        QStringLiteral("windows-1252"), QStringLiteral("ISO-8859-1")
    });
    connect(m_encodingCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SettingsPanel::settingsChanged);
    addSetting(tr("Encoding"), m_encodingCombo);

    // ── Checkboxes ────────────────────────────────────────────────────
    layout->addSpacing(4);

    m_autoHeaderCheck = new QCheckBox(tr("Auto-detect header row"), this);
    m_autoHeaderCheck->setChecked(true);
    connect(m_autoHeaderCheck, &QCheckBox::toggled, this, &SettingsPanel::settingsChanged);
    layout->addWidget(m_autoHeaderCheck);

    m_typeDetectCheck = new QCheckBox(tr("Type detection (numeric/date)"), this);
    m_typeDetectCheck->setChecked(true);
    connect(m_typeDetectCheck, &QCheckBox::toggled, this, &SettingsPanel::settingsChanged);
    layout->addWidget(m_typeDetectCheck);

    m_autoColCheck = new QCheckBox(tr("Auto column width"), this);
    m_autoColCheck->setChecked(true);
    connect(m_autoColCheck, &QCheckBox::toggled, this, &SettingsPanel::settingsChanged);
    layout->addWidget(m_autoColCheck);

    m_freezeCheck = new QCheckBox(tr("Freeze header row"), this);
    m_freezeCheck->setChecked(true);
    connect(m_freezeCheck, &QCheckBox::toggled, this, &SettingsPanel::settingsChanged);
    layout->addWidget(m_freezeCheck);

    m_filterCheck = new QCheckBox(tr("Add autofilter"), this);
    m_filterCheck->setChecked(true);
    connect(m_filterCheck, &QCheckBox::toggled, this, &SettingsPanel::settingsChanged);
    layout->addWidget(m_filterCheck);

    // ── Nested tables ─────────────────────────────────────────────────
    layout->addSpacing(4);
    m_nestedCombo = new QComboBox(this);
    m_nestedCombo->addItems({
        tr("Skip inner tables"),
        tr("Flatten into parent"),
        tr("Separate sheets")
    });
    connect(m_nestedCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SettingsPanel::settingsChanged);
    addSetting(tr("Nested tables"), m_nestedCombo);

    // ── Preview rows ──────────────────────────────────────────────────
    m_previewSpin = new QSpinBox(this);
    m_previewSpin->setRange(100, 10'000);
    m_previewSpin->setSingleStep(100);
    m_previewSpin->setValue(1000);
    connect(m_previewSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &SettingsPanel::settingsChanged);
    addSetting(tr("Preview rows"), m_previewSpin);

    // ── Theme ─────────────────────────────────────────────────────────
    m_themeCombo = new QComboBox(this);
    m_themeCombo->addItems({tr("Dark"), tr("Light"), tr("System")});
    connect(m_themeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SettingsPanel::settingsChanged);
    addSetting(tr("Theme"), m_themeCombo);

    layout->addStretch();
}

// ═══════════════════════════════════════════════════════════════════════
//  Getters
// ═══════════════════════════════════════════════════════════════════════

int     SettingsPanel::maxRows()       const { return m_maxRowsSpin->value(); }
int     SettingsPanel::perSheetLimit() const { return m_perSheetSpin->value(); }
bool    SettingsPanel::autoHeader()    const { return m_autoHeaderCheck->isChecked(); }
bool    SettingsPanel::typeDetection() const { return m_typeDetectCheck->isChecked(); }
bool    SettingsPanel::autoColWidth()  const { return m_autoColCheck->isChecked(); }
bool    SettingsPanel::freezeHeader()  const { return m_freezeCheck->isChecked(); }
bool    SettingsPanel::addFilter()     const { return m_filterCheck->isChecked(); }
int     SettingsPanel::nestedMode()    const { return m_nestedCombo->currentIndex(); }
int     SettingsPanel::previewRows()   const { return m_previewSpin->value(); }

QString SettingsPanel::encoding() const
{
    int idx = m_encodingCombo->currentIndex();
    if (idx == 0) return QStringLiteral("auto");
    return m_encodingCombo->currentText();
}

// ═══════════════════════════════════════════════════════════════════════
//  Persistence
// ═══════════════════════════════════════════════════════════════════════

void SettingsPanel::loadSettings()
{
    QSettings s(QStringLiteral("Calclabz"), QStringLiteral("html2xlsx"));
    s.beginGroup(QStringLiteral("conversion"));
    m_maxRowsSpin->setValue(s.value(QStringLiteral("maxRows"), 1'000'000).toInt());
    m_perSheetSpin->setValue(s.value(QStringLiteral("perSheetLimit"), 500'000).toInt());
    m_encodingCombo->setCurrentIndex(s.value(QStringLiteral("encodingIdx"), 0).toInt());
    m_autoHeaderCheck->setChecked(s.value(QStringLiteral("autoHeader"), true).toBool());
    m_typeDetectCheck->setChecked(s.value(QStringLiteral("typeDetect"), true).toBool());
    m_autoColCheck->setChecked(s.value(QStringLiteral("autoColWidth"), true).toBool());
    m_freezeCheck->setChecked(s.value(QStringLiteral("freezeHeader"), true).toBool());
    m_filterCheck->setChecked(s.value(QStringLiteral("addFilter"), true).toBool());
    m_nestedCombo->setCurrentIndex(s.value(QStringLiteral("nestedMode"), 0).toInt());
    m_previewSpin->setValue(s.value(QStringLiteral("previewRows"), 1000).toInt());
    m_themeCombo->setCurrentIndex(s.value(QStringLiteral("themeIdx"), 0).toInt());
    s.endGroup();
}

void SettingsPanel::saveSettings()
{
    QSettings s(QStringLiteral("Calclabz"), QStringLiteral("html2xlsx"));
    s.beginGroup(QStringLiteral("conversion"));
    s.setValue(QStringLiteral("maxRows"), m_maxRowsSpin->value());
    s.setValue(QStringLiteral("perSheetLimit"), m_perSheetSpin->value());
    s.setValue(QStringLiteral("encodingIdx"), m_encodingCombo->currentIndex());
    s.setValue(QStringLiteral("autoHeader"), m_autoHeaderCheck->isChecked());
    s.setValue(QStringLiteral("typeDetect"), m_typeDetectCheck->isChecked());
    s.setValue(QStringLiteral("autoColWidth"), m_autoColCheck->isChecked());
    s.setValue(QStringLiteral("freezeHeader"), m_freezeCheck->isChecked());
    s.setValue(QStringLiteral("addFilter"), m_filterCheck->isChecked());
    s.setValue(QStringLiteral("nestedMode"), m_nestedCombo->currentIndex());
    s.setValue(QStringLiteral("previewRows"), m_previewSpin->value());
    s.setValue(QStringLiteral("themeIdx"), m_themeCombo->currentIndex());
    s.endGroup();
}
