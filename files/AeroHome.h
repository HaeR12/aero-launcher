// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QQuickWidget>
#include <QVariantList>

class AeroHome : public QQuickWidget {
    Q_OBJECT
    Q_PROPERTY(QVariantList instances READ instances NOTIFY changed)
   public:
    explicit AeroHome(QWidget* parent = nullptr);
    QVariantList instances() const;
    Q_INVOKABLE void play(const QString& id);
    Q_INVOKABLE void manage(const QString& id);
   signals:
    void changed();
};
