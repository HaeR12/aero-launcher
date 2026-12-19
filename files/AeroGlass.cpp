// SPDX-License-Identifier: GPL-3.0-only
#include "AeroGlass.h"

#include <QApplication>
#include <QDialog>
#include <QEasingCurve>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QLibrary>
#include <QPropertyAnimation>
#include <QToolButton>
#include <QWidget>

#include "AeroTheme.h"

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

AeroGlass::AeroGlass(QObject* parent) : QObject(parent)
{
    connect(AeroTheme::instance(), &AeroTheme::changed, this, &AeroGlass::reapplyTheme);
}

void AeroGlass::install()
{
    static bool installed = false;
    if (installed || !qApp)
        return;
    installed = true;
    qApp->installEventFilter(new AeroGlass(qApp));
}

void AeroGlass::addHoverGlow(QWidget* widget, const QColor& color)
{
    if (widget && !widget->graphicsEffect())
        new HoverGlow(widget, color);
}

void AeroGlass::markPrimary(QWidget* button)
{
    button->setProperty("aeroPrimary", true);
    button->setStyleSheet(AeroTheme::instance()->primaryButtonStyle());
}

bool AeroGlass::eligible(QWidget* widget)
{
    if (!widget->isWindow() || widget->testAttribute(Qt::WA_DontShowOnScreen))
        return false;
    const auto type = widget->windowType();
    return type == Qt::Window || type == Qt::Dialog;
}

void AeroGlass::polishChild(QWidget* widget)
{
    // The Launch split button of the instance window is the primary call to action.
    if (auto* button = qobject_cast<QToolButton*>(widget)) {
        if (button->popupMode() == QToolButton::MenuButtonPopup && widget->window() &&
            qstrcmp(widget->window()->metaObject()->className(), "InstanceWindow") == 0 && !button->property("aeroPrimary").toBool())
            markPrimary(button);
    }
}

void AeroGlass::reapplyTheme()
{
    for (auto* widget : QApplication::allWidgets()) {
        if (widget->property("aeroStyled").toBool() && widget->isWindow()) {
            widget->setStyleSheet(widget->property("aeroBaseStyle").toString() + AeroTheme::instance()->windowStyle());
            applyTitleBar(widget);
        } else if (widget->property("aeroPrimary").toBool()) {
            widget->setStyleSheet(AeroTheme::instance()->primaryButtonStyle());
        }
    }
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
        widget->setProperty("aeroBaseStyle", widget->styleSheet());
        widget->setStyleSheet(widget->styleSheet() + AeroTheme::instance()->windowStyle());
    } else if (type == QEvent::Show && widget->property("aeroStyled").toBool() && !widget->property("aeroShown").toBool()) {
        widget->setProperty("aeroShown", true);
        applyTitleBar(widget);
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

// Dark title bar in the theme colours (Windows 11). Loaded dynamically: Prism builds with NOGDI, which breaks dwmapi.h.
void AeroGlass::applyTitleBar(QWidget* widget)
{
#ifdef Q_OS_WIN
    using SetAttribute = long(__stdcall*)(void*, unsigned long, const void*, unsigned long);
    static QLibrary dwm("dwmapi");
    auto setAttribute = reinterpret_cast<SetAttribute>(dwm.resolve("DwmSetWindowAttribute"));
    if (!setAttribute)
        return;
    auto colorref = [](const QColor& c) -> unsigned long { return (unsigned long)(c.red() | (c.green() << 8) | (c.blue() << 16)); };
    void* hwnd = reinterpret_cast<void*>(widget->winId());
    const int dark = 1;
    setAttribute(hwnd, 20, &dark, sizeof(dark));  // DWMWA_USE_IMMERSIVE_DARK_MODE
    const unsigned long caption = colorref(AeroTheme::instance()->bg1());
    const unsigned long text = colorref(AeroTheme::instance()->ink());
    setAttribute(hwnd, 35, &caption, sizeof(caption));  // DWMWA_CAPTION_COLOR (ignored before Windows 11)
    setAttribute(hwnd, 34, &caption, sizeof(caption));  // DWMWA_BORDER_COLOR
    setAttribute(hwnd, 36, &text, sizeof(text));        // DWMWA_TEXT_COLOR
#else
    Q_UNUSED(widget)
#endif
}
