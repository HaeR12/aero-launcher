// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QColor>
#include <QObject>
#include <QString>

class QWidget;

// Applies the Aero theme (frosted-glass style sheet, themed title bar, small animations) to every top-level window.
class AeroGlass : public QObject {
    Q_OBJECT
   public:
    static void install();
    static void addHoverGlow(QWidget* widget, const QColor& color);
    static void markPrimary(QWidget* button);

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    explicit AeroGlass(QObject* parent);
    void reapplyTheme();
    static bool eligible(QWidget* widget);
    static void polishChild(QWidget* widget);
    static void applyTitleBar(QWidget* widget);
};
