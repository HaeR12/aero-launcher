// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QHash>
#include <QImage>
#include <QPoint>
#include <QUrl>
#include <QWidget>
#include <functional>
#include <memory>

#include "minecraft/skins/SkinModel.h"
#include "ui/dialogs/skins/draw/SkinOpenGLWindow.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QNetworkAccessManager;

class AeroSidebar : public QWidget, public SkinProvider {
    Q_OBJECT
   public:
    explicit AeroSidebar(QWidget* parent = nullptr);
    SkinModel* getSelectedSkin() override { return m_model.get(); }
    QHash<QString, QImage> capes() override { return m_capes; }
    void setSelectedId(const QString& id);

   signals:
    void selectRequested(const QString& id);
    void navigationRequested(const QString& what, const QPoint& globalPos);

   private:
    void applyStyle();
    void showThemeMenu(const QPoint& pos);
    void reloadInstances();
    void accountChanged();
    void loadSkin();
    void loadCapes();
    void selectCape(const QString& id);
    void refreshFriends();
    void friendAction(const QString& type, const QString& name, const QString& profileId);
    void showFriends(const QByteArray& json);
    void addRow(const QString& name, const QString& subtitle, const QList<QPair<QString, std::function<void()>>>& buttons);
    void fetchImage(const QUrl& url, std::function<void(const QImage&)> done);
    void api(const QByteArray& method, const QString& url, const QByteArray& body, std::function<void(int, QByteArray)> done);

    QNetworkAccessManager* m_net;
    QListWidget* m_instances = nullptr;
    QString m_selected;
    bool m_reloadPending = false;
    SkinOpenGLWindow* m_view = nullptr;
    QLabel* m_name;
    QLabel* m_note;
    QLabel* m_friendsTitle;
    QListWidget* m_capeList;
    QListWidget* m_friendList;
    QLineEdit* m_addEdit;
    std::unique_ptr<SkinModel> m_model;
    QHash<QString, QImage> m_capes;
    QString m_skinKey;
    QMetaObject::Connection m_changedConn;
    bool m_retried = false;
};
