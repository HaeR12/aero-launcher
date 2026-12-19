// SPDX-License-Identifier: GPL-3.0-only
#include "AeroTheme.h"

#include <QSettings>

namespace {
struct Preset {
    const char* name;
    const char *bg0, *bg1, *bg2;
    const char *accent, *accentHover, *accentPressed, *onAccent;
    const char *hero1, *hero2;
};

const Preset kPresets[] = {
    { "Ocean Blue", "#2a4a78", "#12223b", "#0a1424", "#1f7bf2", "#3b8cff", "#1a68d1", "#ffffff", "#4a4b80", "#d8855f" },
    { "Forest", "#1d4a3c", "#0e2a22", "#07150f", "#35c46b", "#55d885", "#2aa558", "#04200d", "#1f5a47", "#b4c95a" },
    { "Violet Dusk", "#3a2f6b", "#1a1535", "#0d0a1f", "#8b5cf6", "#a37bff", "#7443dd", "#ffffff", "#53357f", "#e0709a" },
    { "Sunset Amber", "#5a3a2a", "#2a1a14", "#140c09", "#f59e0b", "#ffb52e", "#d98606", "#1a0f00", "#7a3f2a", "#f0a050" },
    { "Graphite", "#3a3f4a", "#1a1d24", "#0d0f13", "#6ea8fe", "#8ebcff", "#5590e6", "#07121f", "#3c4660", "#8a93a8" },
};
constexpr int kPresetCount = sizeof(kPresets) / sizeof(kPresets[0]);
}  // namespace

AeroTheme::AeroTheme()
{
    QSettings settings("AeroLauncher", "Aero");
    m_preset = qBound(0, settings.value("theme/preset", 0).toInt(), kPresetCount - 1);
}

AeroTheme* AeroTheme::instance()
{
    static AeroTheme* theme = new AeroTheme;
    return theme;
}

QStringList AeroTheme::names() const
{
    QStringList list;
    for (const auto& preset : kPresets)
        list << QString::fromLatin1(preset.name);
    return list;
}

void AeroTheme::setPreset(int index)
{
    index = qBound(0, index, kPresetCount - 1);
    if (index == m_preset)
        return;
    m_preset = index;
    QSettings("AeroLauncher", "Aero").setValue("theme/preset", index);
    emit changed();
}

QString AeroTheme::name() const { return QString::fromLatin1(kPresets[m_preset].name); }
QColor AeroTheme::bg0() const { return QColor(kPresets[m_preset].bg0); }
QColor AeroTheme::bg1() const { return QColor(kPresets[m_preset].bg1); }
QColor AeroTheme::bg2() const { return QColor(kPresets[m_preset].bg2); }
QColor AeroTheme::accent() const { return QColor(kPresets[m_preset].accent); }
QColor AeroTheme::accentHover() const { return QColor(kPresets[m_preset].accentHover); }
QColor AeroTheme::accentPressed() const { return QColor(kPresets[m_preset].accentPressed); }
QColor AeroTheme::onAccent() const { return QColor(kPresets[m_preset].onAccent); }
QColor AeroTheme::hero1() const { return QColor(kPresets[m_preset].hero1); }
QColor AeroTheme::hero2() const { return QColor(kPresets[m_preset].hero2); }

QString AeroTheme::rgba(const QColor& c, int alpha)
{
    return QString("rgba(%1,%2,%3,%4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(alpha);
}

QString AeroTheme::windowGradient() const
{
    return QString("qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 %1, stop:0.45 %2, stop:1 %3)").arg(bg0().name(), bg1().name(), bg2().name());
}

QString AeroTheme::primaryButtonStyle() const
{
    return QString(
               "QToolButton { background: %1; color: %4; font-weight: 600; border: 1px solid %1; border-radius: 8px; padding: 6px 12px; }"
               "QToolButton:hover { background: %2; border-color: %2; }"
               "QToolButton:pressed { background: %3; border-color: %3; }"
               "QToolButton:focus { border: 2px solid #ffffff; padding: 5px 11px; }"
               "QToolButton:disabled { background: %5; border-color: transparent; color: rgba(255,255,255,120); font-weight: normal; }"
               "QToolButton::menu-button { border: none; border-left: 1px solid rgba(255,255,255,80); width: 20px; }")
        .arg(accent().name(), accentHover().name(), accentPressed().name(), onAccent().name(), rgba(accent(), 70));
}

QString AeroTheme::windowStyle() const
{
    const QString accentName = accent().name();
    const QString text = "#e8f0ff";
    const QString field = "rgba(8,16,30,150)";
    const QString edge = "rgba(255,255,255,34)";
    return QString(R"(
QDialog, QMainWindow { background: %1; color: %2; }
QLabel, QCheckBox, QRadioButton, QGroupBox { color: %2; }
QToolBar, QStatusBar { background: transparent; border: none; }
QGroupBox { border: 1px solid %5; border-radius: 12px; margin-top: 12px; padding-top: 10px; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; }
QPushButton, QToolButton { background: rgba(255,255,255,18); color: %2; border: 1px solid rgba(255,255,255,36); border-radius: 8px; padding: 5px 12px; }
QPushButton:hover, QToolButton:hover { background: rgba(255,255,255,34); border-color: rgba(255,255,255,70); }
QPushButton:pressed, QToolButton:pressed { background: rgba(255,255,255,48); }
QPushButton:focus, QToolButton:focus { border: 1px solid %3; }
QPushButton:disabled, QToolButton:disabled { color: rgba(232,240,255,90); background: rgba(255,255,255,8); border-color: rgba(255,255,255,18); }
QPushButton:default { background: %3; border-color: %3; color: %6; font-weight: 600; }
QPushButton:default:hover { background: %7; border-color: %7; }
QPushButton:default:pressed { background: %8; border-color: %8; }
QPushButton:default:focus { border: 2px solid white; padding: 4px 11px; }
QLineEdit, QPlainTextEdit, QTextEdit, QSpinBox, QDoubleSpinBox, QComboBox, QAbstractScrollArea {
    background: %4; color: %2; border: 1px solid %5; border-radius: 8px; selection-background-color: %3; selection-color: %6; }
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus { border-color: %3; }
QListView, QTreeView, QTableView { alternate-background-color: rgba(255,255,255,10); gridline-color: rgba(255,255,255,24); }
QListView::item:hover, QTreeView::item:hover, QTableView::item:hover { background: rgba(255,255,255,18); }
QListView::item:selected, QTreeView::item:selected, QTableView::item:selected { background: %3; color: %6; }
QHeaderView::section { background: rgba(255,255,255,14); color: %2; border: none; padding: 4px; }
QTabWidget::pane { border: 1px solid %5; border-radius: 10px; }
QTabBar::tab { background: transparent; color: #93a7c6; padding: 6px 14px; border-radius: 8px; }
QTabBar::tab:selected { background: %3; color: %6; }
QTabBar::tab:hover:!selected { background: rgba(255,255,255,24); }
QProgressBar { border: 1px solid %5; border-radius: 8px; text-align: center; color: %2; background: %4; }
QProgressBar::chunk { background: %3; border-radius: 7px; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle:vertical { background: rgba(147,167,198,110); border-radius: 5px; min-height: 24px; }
QScrollBar::handle:horizontal { background: rgba(147,167,198,110); border-radius: 5px; min-width: 24px; }
QScrollBar::handle:hover { background: rgba(147,167,198,180); }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QMenu { background: %9; color: %2; border: 1px solid rgba(255,255,255,40); border-radius: 10px; padding: 4px; }
QMenu::item { padding: 6px 22px; border-radius: 6px; }
QMenu::item:selected { background: %3; color: %6; }
QMenu::separator { height: 1px; background: rgba(255,255,255,30); margin: 4px 8px; }
QToolTip { background: %9; color: %2; border: 1px solid rgba(255,255,255,40); }
)")
        .arg(windowGradient(), text, accentName, field, edge, onAccent().name(), accentHover().name(), accentPressed().name(), bg1().name());
}
