// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QQuickWidget>
#include <QVariantList>

class AeroHome : public QQuickWidget {
    Q_OBJECT
    Q_PROPERTY(QVariantList instances READ instances NOTIFY changed)
    Q_PROPERTY(QString accountName READ accountName NOTIFY changed)
   public:
    explicit AeroHome(QWidget* parent = nullptr);
    QVariantList instances() const;
    QString accountName() const;
    Q_INVOKABLE void play(const QString& id);
    Q_INVOKABLE void manage(const QString& id);
    Q_INVOKABLE void addInstance() { emit addInstanceRequested(); }
    Q_INVOKABLE void openSettings() { emit settingsRequested(); }
   signals:
    void changed();
    void addInstanceRequested();
    void settingsRequested();
};
