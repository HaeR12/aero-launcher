// SPDX-License-Identifier: GPL-3.0-only
#include "AeroHome.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QUrl>

#include "Application.h"
#include "InstanceList.h"
#include "icons/IconList.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"

namespace {
QString minecraftVersion(const QString& root)
{
    QFile file(root + "/mmc-pack.json");
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const auto components = QJsonDocument::fromJson(file.readAll()).object().value("components").toArray();
    for (const auto& value : components) {
        const auto component = value.toObject();
        if (component.value("uid").toString() == "net.minecraft")
            return component.value("version").toString();
    }
    return {};
}

class IconProvider : public QQuickImageProvider {
   public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}
    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requested) override
    {
        const QSize wanted = requested.isValid() ? requested : QSize(64, 64);
        QIcon icon = APPLICATION->icons()->getIcon(QUrl::fromPercentEncoding(id.toUtf8()));
        if (icon.isNull())
            icon = APPLICATION->icons()->getIcon("default");
        const QPixmap pixmap = icon.pixmap(wanted);
        if (size)
            *size = pixmap.size();
        return pixmap;
    }
};
}  // namespace

AeroHome::AeroHome(QWidget* parent) : QQuickWidget(parent)
{
    Q_INIT_RESOURCE(aero);
    auto* list = APPLICATION->instances();
    connect(list, &InstanceList::instancesChanged, this, &AeroHome::changed);
    connect(list, &QAbstractItemModel::dataChanged, this, &AeroHome::changed);
    connect(list, &QAbstractItemModel::rowsInserted, this, &AeroHome::changed);
    connect(list, &QAbstractItemModel::rowsRemoved, this, &AeroHome::changed);
    connect(list, &QAbstractItemModel::modelReset, this, &AeroHome::changed);
    connect(APPLICATION->accounts(), &AccountList::defaultAccountChanged, this, &AeroHome::changed);

    engine()->addImageProvider("aeroicons", new IconProvider);
    setResizeMode(QQuickWidget::SizeRootObjectToView);
    rootContext()->setContextProperty("aero", this);
    setSource(QUrl("qrc:/aero/AeroHome.qml"));
}

QVariantList AeroHome::instances() const
{
    QVariantList result;
    auto* list = APPLICATION->instances();
    for (int i = 0; i < list->count(); ++i) {
        auto* instance = list->at(i);
        result << QVariantMap{ { "id", instance->id() },
                               { "name", instance->name() },
                               { "version", minecraftVersion(instance->instanceRoot()) },
                               { "icon", instance->iconKey() },
                               { "group", list->getInstanceGroup(instance->id()) },
                               { "lastPlayed", instance->lastLaunch() },
                               { "playtime", qint64(instance->totalTimePlayed()) } };
    }
    return result;
}

QString AeroHome::accountName() const
{
    auto account = APPLICATION->accounts()->defaultAccount();
    return account ? account->profileName() : QString();
}

void AeroHome::play(const QString& id)
{
    if (auto* instance = APPLICATION->instances()->getInstanceById(id))
        APPLICATION->launch(instance);
}

void AeroHome::manage(const QString& id)
{
    if (auto* instance = APPLICATION->instances()->getInstanceById(id))
        APPLICATION->showInstanceWindow(instance);
}
