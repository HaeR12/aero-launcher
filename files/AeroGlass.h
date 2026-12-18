// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QColor>
#include <QObject>
#include <QString>

class QWidget;

// Applies the Aero glass theme (acrylic backdrop on Windows 11, translucent styling) to every top-level window.
class AeroGlass : public QObject {
    Q_OBJECT
   public:
    static void install();
    static bool enabled();
    static void addHoverGlow(QWidget* widget, const QColor& color);
    static QString primaryButtonStyle();

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    explicit AeroGlass(QObject* parent) : QObject(parent) {}
    static bool eligible(QWidget* widget);
    static void polishChild(QWidget* widget);
    static void applyBackdrop(QWidget* widget);
};
