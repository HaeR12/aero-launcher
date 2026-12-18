// SPDX-License-Identifier: GPL-3.0-only
#include "AeroGlass.h"

#include <QApplication>
#include <QDialog>
#include <QEasingCurve>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QPalette>
#include <QPropertyAnimation>
#include <QToolButton>
#include <QSysInfo>
#include <QWidget>

#include <QLibrary>

namespace {
QString glassStyle(bool glass)
{
    const QString window = glass ? "rgba(10,20,36,175)" : "#12223b";
    const QString field = glass ? "rgba(14,26,46,170)" : "#0e1a2e";
    const QString button = glass ? "rgba(255,255,255,18)" : "rgba(255,255,255,18)";
    return QString(R"(
QDialog, QMainWindow { background-color: %1; color: #eef4ff; }
QLabel, QCheckBox, QRadioButton, QGroupBox { color: #eef4ff; }
QToolBar, QStatusBar { background: transparent; border: none; }
QGroupBox { border: 1px solid rgba(95,143,208,70); border-radius: 12px; margin-top: 12px; padding-top: 10px; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; }
QPushButton, QToolButton { background: rgba(255,255,255,18); color: #e8f0ff; border: 1px solid rgba(255,255,255,36); border-radius: 8px; padding: 5px 12px; }
QPushButton:hover, QToolButton:hover { background: rgba(255,255,255,34); border-color: rgba(255,255,255,70); }
QPushButton:pressed, QToolButton:pressed { background: rgba(255,255,255,48); }
QPushButton:focus, QToolButton:focus { border: 1px solid #7ab8ff; }
QPushButton:disabled, QToolButton:disabled { color: rgba(232,240,255,90); background: rgba(255,255,255,8); border-color: rgba(255,255,255,18); }
QPushButton:default { background: #1f7bf2; border-color: #1f7bf2; color: white; font-weight: 600; }
QPushButton:default:hover { background: #3b8cff; border-color: #3b8cff; }
QPushButton:default:pressed { background: #1a68d1; border-color: #1a68d1; }
QPushButton:default:focus { border: 2px solid white; padding: 4px 11px; }
QLineEdit, QPlainTextEdit, QTextEdit, QSpinBox, QDoubleSpinBox, QComboBox, QAbstractScrollArea {
    background: %2; color: #eef4ff; border: 1px solid rgba(95,143,208,80); border-radius: 8px; selection-background-color: #1f7bf2; }
QListView, QTreeView, QTableView { alternate-background-color: rgba(255,255,255,12); gridline-color: rgba(95,143,208,40); }
QHeaderView::section { background: rgba(20,34,56,200); color: #eef4ff; border: none; padding: 4px; }
QTabWidget::pane { border: 1px solid rgba(95,143,208,70); border-radius: 10px; }
QTabBar::tab { background: transparent; color: #93a7c6; padding: 6px 14px; border-radius: 8px; }
QTabBar::tab:selected { background: rgba(31,123,242,170); color: white; }
QTabBar::tab:hover:!selected { background: rgba(58,90,148,150); }
QProgressBar { border: 1px solid rgba(95,143,208,80); border-radius: 8px; text-align: center; color: #eef4ff; background: %2; }
QProgressBar::chunk { background: #1f7bf2; border-radius: 7px; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle:vertical { background: rgba(147,167,198,110); border-radius: 5px; min-height: 24px; }
QScrollBar::handle:horizontal { background: rgba(147,167,198,110); border-radius: 5px; min-width: 24px; }
QScrollBar::handle:hover { background: rgba(147,167,198,180); }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QMenu { background: #12223b; color: #eef4ff; border: 1px solid rgba(95,143,208,90); border-radius: 10px; padding: 4px; }
QMenu::item { padding: 6px 22px; border-radius: 6px; }
QMenu::item:selected { background: #1f7bf2; }
QMenu::separator { height: 1px; background: rgba(95,143,208,60); margin: 4px 8px; }
QToolTip { background: #12223b; color: #eef4ff; border: 1px solid rgba(95,143,208,90); }
    border: 1px solid #7ab8ff; border-radius: 8px; padding: 6px 12px; }
)")
        .arg(window, field, button);
}

}  // namespace

QString AeroGlass::primaryButtonStyle()
{
    return QStringLiteral(
        "QToolButton { background: #1f7bf2; color: white; font-weight: 600; border: 1px solid #1f7bf2; border-radius: 8px; padding: 6px 12px; }"
        "QToolButton:hover { background: #3b8cff; border-color: #3b8cff; }"
        "QToolButton:pressed { background: #1a68d1; border-color: #1a68d1; }"
        "QToolButton:focus { border: 2px solid #ffffff; padding: 5px 11px; }"
        "QToolButton:disabled { background: rgba(31,123,242,70); border-color: transparent; color: rgba(255,255,255,120); font-weight: normal; }"
        "QToolButton::menu-button { border: none; border-left: 1px solid rgba(255,255,255,80); width: 20px; }");
}

namespace {
// Animates the blur radius of a drop shadow while the pointer is over a widget.
class HoverGlow : public QObject {
   public:
    HoverGlow(QWidget* target, const QColor& color) : QObject(target), m_target(target)
    {
        m_effect = new QGraphicsDropShadowEffect(target);
        m_effect->setColor(color);
        m_effect->setOffset(0, 0);
        m_effect->setBlurRadius(0);
        target->setGraphicsEffect(m_effect);
        m_animation = new QPropertyAnimation(m_effect, "blurRadius", this);
        m_animation->setDuration(180);
        target->installEventFilter(this);
    }

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == m_target && (event->type() == QEvent::Enter || event->type() == QEvent::Leave)) {
            m_animation->stop();
            m_animation->setEndValue(event->type() == QEvent::Enter ? 26.0 : 0.0);
            m_animation->start();
        }
        return false;
    }

   private:
    QWidget* m_target;
    QGraphicsDropShadowEffect* m_effect;
    QPropertyAnimation* m_animation;
};
}  // namespace

void AeroGlass::install()
{
    static bool installed = false;
    if (installed || !qApp)
        return;
    installed = true;
    qApp->installEventFilter(new AeroGlass(qApp));
}

bool AeroGlass::enabled()
{
    static const bool value = [] {
#ifdef Q_OS_WIN
        if (qEnvironmentVariable("AERO_GLASS") == "0")
            return false;
        const auto parts = QSysInfo::kernelVersion().split('.');
        return parts.size() >= 3 && parts[2].toInt() >= 22621;  // Windows 11 22H2 or newer
#else
        return false;
#endif
    }();
    return value;
}

void AeroGlass::addHoverGlow(QWidget* widget, const QColor& color)
{
    if (widget && !widget->graphicsEffect())
        new HoverGlow(widget, color);
}

void AeroGlass::polishChild(QWidget* widget)
{
    const char* name = widget->metaObject()->className();
    if (qstrcmp(name, "PageContainer") == 0) {
        // Pages are swapped with a QStackedLayout; in a translucent window nothing wiped the area of the page that was
        // hidden, so old pages stayed visible behind the new one. An opaque background clears it on every repaint.
        widget->setAutoFillBackground(true);
        QPalette palette = widget->palette();
        palette.setColor(QPalette::Window, QColor("#0f1c30"));
        widget->setPalette(palette);
    } else if (auto* button = qobject_cast<QToolButton*>(widget)) {
        // The Launch split button of the instance window is the primary call to action.
        if (button->popupMode() == QToolButton::MenuButtonPopup && widget->window() &&
            qstrcmp(widget->window()->metaObject()->className(), "InstanceWindow") == 0)
            button->setStyleSheet(primaryButtonStyle());
    }
}

bool AeroGlass::eligible(QWidget* widget)
{
    if (!widget->isWindow() || widget->testAttribute(Qt::WA_DontShowOnScreen))
        return false;
    const auto type = widget->windowType();
    return type == Qt::Window || type == Qt::Dialog;
}

bool AeroGlass::eventFilter(QObject* watched, QEvent* event)
{
    const auto type = event->type();
    if (type != QEvent::Polish && type != QEvent::Show)
        return false;
    auto* widget = qobject_cast<QWidget*>(watched);
    if (!widget)
        return false;
    if (type == QEvent::Polish && !widget->isWindow()) {
        polishChild(widget);
        return false;
    }
    if (!eligible(widget))
        return false;

    if (type == QEvent::Polish && !widget->property("aeroStyled").toBool()) {
        widget->setProperty("aeroStyled", true);
        if (enabled())
            widget->setAttribute(Qt::WA_TranslucentBackground);
        widget->setStyleSheet(widget->styleSheet() + glassStyle(enabled()));
    } else if (type == QEvent::Show && widget->property("aeroStyled").toBool() && !widget->property("aeroShown").toBool()) {
        widget->setProperty("aeroShown", true);
        applyBackdrop(widget);
        if (qobject_cast<QDialog*>(widget)) {
            auto* slide = new QPropertyAnimation(widget, "pos", widget);
            const QPoint end = widget->pos();
            slide->setDuration(180);
            slide->setStartValue(end + QPoint(0, 16));
            slide->setEndValue(end);
            slide->setEasingCurve(QEasingCurve::OutCubic);
            slide->start(QAbstractAnimation::DeleteWhenStopped);
        }
    }
    return false;
}

void AeroGlass::applyBackdrop(QWidget* widget)
{
#ifdef Q_OS_WIN
    if (!enabled())
        return;
    // Loaded dynamically: Prism builds with NOGDI, which breaks the regular dwmapi.h header.
    using SetAttribute = long(__stdcall*)(void*, unsigned long, const void*, unsigned long);
    using ExtendFrame = long(__stdcall*)(void*, const int*);
    static QLibrary dwm("dwmapi");
    auto setAttribute = reinterpret_cast<SetAttribute>(dwm.resolve("DwmSetWindowAttribute"));
    auto extendFrame = reinterpret_cast<ExtendFrame>(dwm.resolve("DwmExtendFrameIntoClientArea"));
    if (!setAttribute || !extendFrame) {
        widget->setStyleSheet(widget->styleSheet() + "QDialog, QMainWindow { background-color: #12223b; }");
        return;
    }
    void* hwnd = reinterpret_cast<void*>(widget->winId());
    int dark = 1;
    setAttribute(hwnd, 20, &dark, sizeof(dark));  // DWMWA_USE_IMMERSIVE_DARK_MODE
    int backdrop = 3;                             // DWMSBT_TRANSIENTWINDOW (acrylic)
    const long result = setAttribute(hwnd, 38, &backdrop, sizeof(backdrop));  // DWMWA_SYSTEMBACKDROP_TYPE
    const int margins[4] = { -1, -1, -1, -1 };    // left, right, top, bottom
    extendFrame(hwnd, margins);
    if (result < 0)
        widget->setStyleSheet(widget->styleSheet() + "QDialog, QMainWindow { background-color: #12223b; }");
#else
    Q_UNUSED(widget)
#endif
}
