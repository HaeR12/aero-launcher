// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QQuickWidget>
#include <QPoint>
#include <QVariantList>

class AeroHome : public QQuickWidget {
    Q_OBJECT
    Q_PROPERTY(QVariantList instances READ instances NOTIFY changed)
    Q_PROPERTY(QString part READ part CONSTANT)
    Q_PROPERTY(bool glass READ glass CONSTANT)
    Q_PROPERTY(QString selectedId READ selectedId WRITE setSelectedId NOTIFY selectedChanged)
   public:
    AeroHome(const QString& part, QWidget* parent = nullptr);
    QString part() const { return m_part; }
    bool glass() const;
    QString selectedId() const { return m_selected; }
    void setSelectedId(const QString& id)
    {
        if (id != m_selected) {
            m_selected = id;
            emit selectedChanged();
        }
    }
    QVariantList instances() const;
    Q_INVOKABLE void play(const QString& id);
    Q_INVOKABLE void manage(const QString& id);
    Q_INVOKABLE void addInstance() { emit addInstanceRequested(); }
    Q_INVOKABLE void openSettings() { emit settingsRequested(); }
    Q_INVOKABLE void select(const QString& id)
    {
        setSelectedId(id);
        emit selectRequested(id);
    }
    Q_INVOKABLE void navigate(const QString& what, qreal x, qreal y) { emit navigationRequested(what, mapToGlobal(QPoint(int(x), int(y)))); }
   private:
    QString m_part;
    QString m_selected;

   signals:
    void changed();
    void addInstanceRequested();
    void settingsRequested();
    void selectedChanged();
    void selectRequested(const QString& id);
    void navigationRequested(const QString& what, const QPoint& globalPos);
};
