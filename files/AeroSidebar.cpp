// SPDX-License-Identifier: GPL-3.0-only
#include "AeroSidebar.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPixmap>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

#include "Application.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "minecraft/skins/SkinRequests.h"
#include "net/NetJob.h"
#include "tasks/Task.h"

static const char* kFriendsUrl = "https://api.minecraftservices.com/friends";

AeroSidebar::AeroSidebar(QWidget* parent) : QWidget(parent), m_net(new QNetworkAccessManager(this))
{
    setObjectName("aeroSidebar");
    setStyleSheet(
        "#aeroSidebar { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #2f4d7a, stop:0.5 #12223b, stop:1 #0a1424); }"
        "#aeroSidebar QLabel { color: #eef4ff; }"
        "#aeroSidebar QLineEdit, #aeroSidebar QListWidget { background: rgba(20,34,56,170); color: #eef4ff;"
        " border: 1px solid rgba(95,143,208,80); border-radius: 10px; padding: 4px; }"
        "#aeroSidebar QPushButton { background: #22406a; color: #eef4ff; border: 1px solid rgba(95,143,208,80);"
        " border-radius: 8px; padding: 5px 10px; }"
        "#aeroSidebar QPushButton:hover { background: #3a5a94; }"
        "#aeroSidebar QListWidget::item:selected { background: rgba(31,123,242,140); border-radius: 8px; }");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 14, 14, 14);
    layout->setSpacing(8);

    m_name = new QLabel(this);
    m_name->setStyleSheet("font-size: 16px; font-weight: bold;");
    layout->addWidget(m_name);

    if (SkinOpenGLWindow::hasOpenGL()) {
        m_view = new SkinOpenGLWindow(this, QColor("#0e1a2e"));
        auto* container = QWidget::createWindowContainer(m_view, this);
        container->setMinimumHeight(260);
        layout->addWidget(container, 3);
    } else {
        layout->addWidget(new QLabel(tr("3D preview needs OpenGL."), this));
    }

    layout->addWidget(new QLabel(tr("CHANGE YOUR CAPE"), this));
    m_capeList = new QListWidget(this);
    m_capeList->setViewMode(QListView::IconMode);
    m_capeList->setFlow(QListView::LeftToRight);
    m_capeList->setWrapping(false);
    m_capeList->setMovement(QListView::Static);
    m_capeList->setIconSize(QSize(30, 48));
    m_capeList->setFixedHeight(84);
    layout->addWidget(m_capeList);
    connect(m_capeList, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) { selectCape(item->data(Qt::UserRole).toString()); });

    auto* friendsHeader = new QHBoxLayout;
    friendsHeader->addWidget(new QLabel(tr("FRIENDS"), this), 1);
    auto* reload = new QPushButton(tr("Refresh"), this);
    friendsHeader->addWidget(reload);
    layout->addLayout(friendsHeader);
    connect(reload, &QPushButton::clicked, this, &AeroSidebar::refreshFriends);

    auto* addRowLayout = new QHBoxLayout;
    m_addEdit = new QLineEdit(this);
    m_addEdit->setPlaceholderText(tr("Add a friend by username"));
    auto* addButton = new QPushButton(tr("Add"), this);
    addRowLayout->addWidget(m_addEdit, 1);
    addRowLayout->addWidget(addButton);
    layout->addLayout(addRowLayout);
    auto addFriend = [this] {
        const auto name = m_addEdit->text().trimmed();
        if (!name.isEmpty())
            friendAction("ADD", name, {});
        m_addEdit->clear();
    };
    connect(addButton, &QPushButton::clicked, this, addFriend);
    connect(m_addEdit, &QLineEdit::returnPressed, this, addFriend);

    m_friendList = new QListWidget(this);
    m_friendList->setSelectionMode(QAbstractItemView::NoSelection);
    layout->addWidget(m_friendList, 2);
    m_note = new QLabel(this);
    m_note->setWordWrap(true);
    layout->addWidget(m_note);

    connect(APPLICATION->accounts(), &AccountList::defaultAccountChanged, this, &AeroSidebar::accountChanged);
    accountChanged();
}

void AeroSidebar::accountChanged()
{
    auto account = APPLICATION->accounts()->defaultAccount();
    m_name->setText(account ? account->profileName() : tr("No account"));
    QObject::disconnect(m_changedConn);
    if (account)
        m_changedConn = connect(account.get(), &MinecraftAccount::changed, this, [this] { loadSkin(); loadCapes(); });
    loadSkin();
    loadCapes();
    refreshFriends();
}

void AeroSidebar::api(const QByteArray& method, const QString& url, const QByteArray& body, std::function<void(int, QByteArray)> done)
{
    auto account = APPLICATION->accounts()->defaultAccount();
    if (!account || account->accessToken().isEmpty()) {
        done(401, {});
        return;
    }
    QNetworkRequest request{ QUrl(url) };
    request.setRawHeader("Authorization", "Bearer " + account->accessToken().toUtf8());
    request.setRawHeader("Accept", "application/json");
    if (!body.isEmpty())
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    auto* reply = m_net->sendCustomRequest(request, method, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply, method, url, body, done] {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto data = reply->readAll();
        reply->deleteLater();
        auto account = APPLICATION->accounts()->defaultAccount();
        if (status == 401 && account && !m_retried) {
            m_retried = true;
            auto task = account->refresh();
            connect(task.get(), &Task::finished, this, [this, task, method, url, body, done] { api(method, url, body, done); });
            task->start();
            return;
        }
        m_retried = false;
        done(status, data);
    });
}

void AeroSidebar::fetchImage(const QUrl& url, std::function<void(const QImage&)> done)
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    auto* reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, done] {
        done(QImage::fromData(reply->readAll()));
        reply->deleteLater();
    });
}

void AeroSidebar::loadSkin()
{
    auto account = APPLICATION->accounts()->defaultAccount();
    if (!account)
        return;
    const auto& profile = account->accountData()->minecraftProfile;
    const QString key = profile.skin.url + profile.skin.variant;
    if (key == m_skinKey || profile.skin.url.isEmpty())
        return;
    m_skinKey = key;
    const bool slim = profile.skin.variant.toUpper() == "SLIM";
    fetchImage(QUrl(profile.skin.url), [this, slim](const QImage& image) {
        if (image.isNull())
            return;
        const auto path = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/aero_skin.png";
        image.save(path, "PNG");
        m_model = std::make_unique<SkinModel>(path);
        m_model->setModel(slim ? SkinModel::SLIM : SkinModel::CLASSIC);
        auto account = APPLICATION->accounts()->defaultAccount();
        if (account)
            m_model->setCapeId(account->accountData()->minecraftProfile.currentCape);
        if (m_view) {
            m_view->updateScene(m_model.get());
            m_view->updateCape(m_capes.value(m_model->getCapeId()));
        }
    });
}

void AeroSidebar::loadCapes()
{
    m_capeList->clear();
    auto account = APPLICATION->accounts()->defaultAccount();
    if (!account)
        return;
    const auto& profile = account->accountData()->minecraftProfile;
    auto* none = new QListWidgetItem(tr("None"));
    none->setData(Qt::UserRole, QString());
    m_capeList->addItem(none);
    if (profile.currentCape.isEmpty())
        m_capeList->setCurrentItem(none);
    for (const auto& cape : profile.capes) {
        const QString id = cape.id;
        const QString current = profile.currentCape;
        fetchImage(QUrl(cape.url), [this, id, current, alias = cape.alias](const QImage& image) {
            if (image.isNull())
                return;
            m_capes[id] = image;
            auto* item = new QListWidgetItem(QIcon(QPixmap::fromImage(image.copy(1, 1, 10, 16).scaled(30, 48))), QString());
            item->setToolTip(alias);
            item->setData(Qt::UserRole, id);
            m_capeList->addItem(item);
            if (id == current) {
                m_capeList->setCurrentItem(item);
                if (m_view && m_model)
                    m_view->updateCape(image);
            }
        });
    }
}

void AeroSidebar::selectCape(const QString& id)
{
    auto account = APPLICATION->accounts()->defaultAccount();
    if (!account)
        return;
    if (m_model)
        m_model->setCapeId(id);
    if (m_view)
        m_view->updateCape(m_capes.value(id));
    NetJob::Ptr job{ new NetJob(tr("Change cape"), APPLICATION->network(), 1) };
    job->addNetAction(makeCapeChangeRequest(account->accessToken(), id));
    job->addTask(account->refresh().staticCast<Task>());
    connect(job.get(), &Task::failed, this, [this](QString) { m_note->setText(tr("Could not change the cape.")); });
    connect(job.get(), &Task::finished, this, [job] {});
    job->start();
}

void AeroSidebar::refreshFriends()
{
    api("GET", kFriendsUrl, {}, [this](int status, QByteArray data) {
        if (status == 200) {
            m_note->clear();
            showFriends(data);
        } else {
            m_friendList->clear();
            m_note->setText(status == 401 ? tr("Session expired. Launch a game or sign in again.") : tr("Friends unavailable (HTTP %1).").arg(status));
        }
    });
}

void AeroSidebar::friendAction(const QString& type, const QString& name, const QString& profileId)
{
    QJsonObject body{ { "updateType", type } };
    if (!name.isEmpty())
        body[QStringLiteral("name")] = name;
    if (!profileId.isEmpty())
        body[QStringLiteral("profileId")] = QString(profileId).remove('-');
    api("PUT", kFriendsUrl, QJsonDocument(body).toJson(QJsonDocument::Compact), [this](int status, QByteArray) {
        if (status == 200 || status == 204) {
            m_note->clear();
            refreshFriends();
        } else {
            m_note->setText(tr("Friend request failed (HTTP %1).").arg(status));
        }
    });
}

void AeroSidebar::addRow(const QString& text, const QList<QPair<QString, std::function<void()>>>& buttons)
{
    auto* row = new QWidget;
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(4, 2, 4, 2);
    layout->addWidget(new QLabel(text, row), 1);
    for (const auto& [label, action] : buttons) {
        auto* button = new QPushButton(label, row);
        connect(button, &QPushButton::clicked, this, action);
        layout->addWidget(button);
    }
    auto* item = new QListWidgetItem(m_friendList);
    item->setSizeHint(row->sizeHint());
    m_friendList->setItemWidget(item, row);
}

void AeroSidebar::showFriends(const QByteArray& json)
{
    m_friendList->clear();
    const auto root = QJsonDocument::fromJson(json).object();
    auto list = [&](std::initializer_list<const char*> keys) {
        for (auto key : keys)
            if (root.contains(QString::fromLatin1(key)))
                return root.value(QString::fromLatin1(key)).toArray();
        return QJsonArray();
    };
    auto read = [](const QJsonValue& value) {
        const auto o = value.toObject();
        auto id = o.value("profileId").toString(o.value("uuid").toString(o.value("id").toString()));
        auto name = o.value("name").toString(o.value("profileName").toString());
        return QPair<QString, QString>(name, id);
    };
    for (const auto& value : list({ "incomingRequests", "incomingFriendRequests" })) {
        const auto [name, id] = read(value);
        addRow(tr("%1 wants to be friends").arg(name),
               { { tr("Accept"), [this, id] { friendAction("ADD", {}, id); } }, { tr("Decline"), [this, id] { friendAction("REMOVE", {}, id); } } });
    }
    for (const auto& value : list({ "friends" })) {
        const auto [name, id] = read(value);
        addRow(name, { { tr("Remove"), [this, id] { friendAction("REMOVE", {}, id); } } });
    }
    for (const auto& value : list({ "outgoingRequests", "outgoingFriendRequests" })) {
        const auto [name, id] = read(value);
        addRow(tr("%1 (pending)").arg(name), { { tr("Cancel"), [this, id] { friendAction("REMOVE", {}, id); } } });
    }
    if (m_friendList->count() == 0)
        m_note->setText(tr("No friends yet."));
}
