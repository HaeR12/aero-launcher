// SPDX-License-Identifier: GPL-3.0-only
#include "AeroHome.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlContext>

#include "Application.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"

static QString minecraftVersion(const QString& root)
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

AeroHome::AeroHome(QWidget* parent) : QQuickWidget(parent)
{
    Q_INIT_RESOURCE(aero);
    auto* list = APPLICATION->instances();
    connect(list, &InstanceList::instancesChanged, this, &AeroHome::changed);
    connect(list, &QAbstractItemModel::dataChanged, this, &AeroHome::changed);
    connect(list, &QAbstractItemModel::rowsInserted, this, &AeroHome::changed);
    connect(list, &QAbstractItemModel::rowsRemoved, this, &AeroHome::changed);
    connect(list, &QAbstractItemModel::modelReset, this, &AeroHome::changed);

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
                               { "version", minecraftVersion(instance->instanceRoot()) } };
    }
    return result;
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
