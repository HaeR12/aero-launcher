// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QColor>
#include <QObject>
#include <QString>
#include <QStringList>

// Theme tokens shared by the Qt widgets (through style sheets) and the QML home screen (as properties).
class AeroTheme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList names READ names CONSTANT)
    Q_PROPERTY(int preset READ preset WRITE setPreset NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QColor bg0 READ bg0 NOTIFY changed)
    Q_PROPERTY(QColor bg1 READ bg1 NOTIFY changed)
    Q_PROPERTY(QColor bg2 READ bg2 NOTIFY changed)
    Q_PROPERTY(QColor accent READ accent NOTIFY changed)
    Q_PROPERTY(QColor accentHover READ accentHover NOTIFY changed)
    Q_PROPERTY(QColor accentPressed READ accentPressed NOTIFY changed)
    Q_PROPERTY(QColor onAccent READ onAccent NOTIFY changed)
    Q_PROPERTY(QColor hero1 READ hero1 NOTIFY changed)
    Q_PROPERTY(QColor hero2 READ hero2 NOTIFY changed)
    Q_PROPERTY(QColor ink READ ink CONSTANT)
    Q_PROPERTY(QColor muted READ muted CONSTANT)
   public:
    static AeroTheme* instance();

    QStringList names() const;
    int preset() const { return m_preset; }
    void setPreset(int index);
    QString name() const;
    QColor bg0() const;
    QColor bg1() const;
    QColor bg2() const;
    QColor accent() const;
    QColor accentHover() const;
    QColor accentPressed() const;
    QColor onAccent() const;
    QColor hero1() const;
    QColor hero2() const;
    QColor ink() const { return QColor("#e8f0ff"); }
    QColor muted() const { return QColor("#93a7c6"); }

    QString windowGradient() const;      // qlineargradient(...) for style sheets
    QString windowStyle() const;         // style sheet applied to every top-level window
    QString primaryButtonStyle() const;  // style sheet of the primary call-to-action tool button
    static QString rgba(const QColor& color, int alpha);

   signals:
    void changed();

   private:
    AeroTheme();
    int m_preset = 0;
};
