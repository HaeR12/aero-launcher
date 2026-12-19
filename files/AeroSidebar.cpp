// SPDX-License-Identifier: GPL-3.0-only
#include "AeroSidebar.h"

#include <QActionGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPixmap>
#include <QPushButton>
#include <QStandardPaths>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include "AeroTheme.h"
#include "Application.h"
#include "InstanceList.h"
#include "icons/IconList.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "minecraft/skins/SkinRequests.h"
#include "net/NetJob.h"
#include "tasks/Task.h"

static const char* kFriendsUrl = "https://api.minecraftservices.com/friends";

AeroSidebar::AeroSidebar(QWidget* parent) : QWidget(parent), m_net(new QNetworkAccessManager(this))
{
    Q_INIT_RESOURCE(aero);
    setObjectName("aeroSidebar");

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(14, 14, 0, 14);
    auto* panel = new QFrame(this);
    panel->setObjectName("aeroPanel");
    outer->addWidget(panel);

    // One continuous card: navigation rail | divider | details. Everything shares the same top and bottom edge.
    auto* row = new QHBoxLayout(panel);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);

    auto* rail = new QWidget(panel);
    rail->setFixedWidth(76);
    auto* railLayout = new QVBoxLayout(rail);
    railLayout->setContentsMargins(14, 14, 14, 14);
    railLayout->setSpacing(6);
    m_instances = new QListWidget(rail);
    m_instances->setObjectName("aeroInstances");
    m_instances->setViewMode(QListView::IconMode);
    m_instances->setFlow(QListView::TopToBottom);
    m_instances->setWrapping(false);
    m_instances->setMovement(QListView::Static);
    m_instances->setIconSize(QSize(40, 40));
    m_instances->setGridSize(QSize(48, 52));
    m_instances->setUniformItemSizes(true);
    m_instances->setFrameShape(QFrame::NoFrame);
    m_instances->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_instances->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_instances->setMinimumHeight(60);
    railLayout->addWidget(m_instances, 1);
    connect(m_instances, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) { emit selectRequested(item->data(Qt::UserRole).toString()); });

    struct Nav {
        const char* key;
        const char* icon;
        const char* text;
    };
    const Nav items[] = { { "add", "plus", "Add" },        { "folders", "folder", "Folders" }, { "accounts", "user-circle", "Accounts" },
                          { "help", "help-circle", "Help" }, { "menu", "menu-2", "Menu" },        { "theme", "palette", "Theme" },
                          { "settings", "settings", "Settings" } };
    for (const auto& item : items) {
        auto* button = new QToolButton(rail);
        button->setObjectName("aeroNav");
        button->setIcon(QIcon(QString(":/aero/icons/%1.svg").arg(item.icon)));
        button->setIconSize(QSize(20, 20));
        button->setText(tr(item.text));
        button->setToolTip(tr(item.text));
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setFixedSize(48, 48);
        button->setCursor(Qt::PointingHandCursor);
        railLayout->addWidget(button, 0, Qt::AlignHCenter);
        const QString key = item.key;
        connect(button, &QToolButton::clicked, this, [this, button, key] {
            const QPoint pos = button->mapToGlobal(QPoint(button->width(), 0));
            if (key == "theme")
                showThemeMenu(pos);
            else
                emit navigationRequested(key, pos);
        });
    }
    row->addWidget(rail);

    auto* divider = new QFrame(panel);
    divider->setObjectName("aeroDivider");
    divider->setFixedWidth(1);
    row->addWidget(divider);
    auto* body = new QWidget(panel);
    row->addWidget(body, 1);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(8);

    m_name = new QLabel(body);
    m_name->setStyleSheet("font-size: 17px; font-weight: bold;");
    layout->addWidget(m_name);
    auto* provider = new QLabel(tr("Microsoft account"), body);
    provider->setObjectName("aeroSub");
    layout->addWidget(provider);

    if (SkinOpenGLWindow::hasOpenGL()) {
        m_view = new SkinOpenGLWindow(this, QColor("#101e34"));
        auto* container = QWidget::createWindowContainer(m_view, body);
        container->setMinimumHeight(160);
        layout->addWidget(container, 3);
    } else {
        layout->addWidget(new QLabel(tr("3D preview needs OpenGL."), body));
    }

    auto* capeTitle = new QLabel(tr("CAPE"), body);
    capeTitle->setObjectName("aeroSection");
    layout->addWidget(capeTitle);
    m_capeList = new QListWidget(body);
    m_capeList->setViewMode(QListView::IconMode);
    m_capeList->setFlow(QListView::LeftToRight);
    m_capeList->setWrapping(false);
    m_capeList->setMovement(QListView::Static);
    m_capeList->setIconSize(QSize(30, 48));
    m_capeList->setFixedHeight(78);
    m_capeList->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    layout->addWidget(m_capeList);
    connect(m_capeList, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) { selectCape(item->data(Qt::UserRole).toString()); });

    auto* friendsHeader = new QHBoxLayout;
    m_friendsTitle = new QLabel(tr("FRIENDS"), body);
    m_friendsTitle->setObjectName("aeroSection");
    friendsHeader->addWidget(m_friendsTitle, 1);
    auto* reload = new QPushButton(body);
    reload->setIcon(QIcon(":/aero/icons/refresh.svg"));
    reload->setIconSize(QSize(16, 16));
    reload->setToolTip(tr("Refresh"));
    reload->setFixedSize(30, 28);
    friendsHeader->addWidget(reload);
    layout->addLayout(friendsHeader);
    connect(reload, &QPushButton::clicked, this, &AeroSidebar::refreshFriends);

    auto* addRowLayout = new QHBoxLayout;
    m_addEdit = new QLineEdit(body);
    m_addEdit->setPlaceholderText(tr("Add a friend by username"));
    auto* addButton = new QPushButton(body);
    addButton->setIcon(QIcon(":/aero/icons/user-plus.svg"));
    addButton->setIconSize(QSize(16, 16));
    addButton->setToolTip(tr("Send friend request"));
    addButton->setFixedSize(34, 30);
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

    m_friendList = new QListWidget(body);
    m_friendList->setSelectionMode(QAbstractItemView::NoSelection);
    m_friendList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_friendList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_friendList->setMinimumHeight(70);
    layout->addWidget(m_friendList, 2);
    m_note = new QLabel(body);
    m_note->setObjectName("aeroSub");
    m_note->setWordWrap(true);
    layout->addWidget(m_note);

    applyStyle();
    connect(AeroTheme::instance(), &AeroTheme::changed, this, &AeroSidebar::applyStyle);
    auto* list = APPLICATION->instances();
    connect(list, &InstanceList::instancesChanged, this, &AeroSidebar::reloadInstances);
    connect(list, &QAbstractItemModel::dataChanged, this, &AeroSidebar::reloadInstances);
    connect(list, &QAbstractItemModel::rowsInserted, this, &AeroSidebar::reloadInstances);
    connect(list, &QAbstractItemModel::rowsRemoved, this, &AeroSidebar::reloadInstances);
    connect(list, &QAbstractItemModel::modelReset, this, &AeroSidebar::reloadInstances);
    reloadInstances();

    connect(APPLICATION->accounts(), &AccountList::defaultAccountChanged, this, &AeroSidebar::accountChanged);
    accountChanged();
}

void AeroSidebar::applyStyle()
{
    auto* theme = AeroTheme::instance();
    const QString accent = theme->accent().name();
    const QString accentSoft = AeroTheme::rgba(theme->accent(), 80);
    setStyleSheet(QString(
        "#aeroPanel { background: rgba(255,255,255,16); border: 1px solid rgba(255,255,255,34); border-radius: 16px; }"
        "#aeroDivider { background: rgba(255,255,255,26); border: none; }"
        "#aeroPanel QLabel { color: #e8f0ff; background: transparent; }"
        "#aeroPanel QLabel#aeroSection { color: #93a7c6; font-size: 10px; font-weight: 600; letter-spacing: 1px; }"
        "#aeroPanel QLabel#aeroSub { color: #93a7c6; font-size: 11px; }"
        "#aeroPanel QLineEdit, #aeroPanel QListWidget { background: rgba(8,16,30,130); color: #e8f0ff;"
        " border: 1px solid rgba(255,255,255,30); border-radius: 8px; padding: 4px; }"
        "#aeroPanel QLineEdit:focus { border-color: %1; }"
        "#aeroPanel QListWidget::item { border-radius: 8px; }"
        "#aeroPanel QListWidget::item:hover { background: rgba(255,255,255,18); }"
        "#aeroPanel QListWidget::item:selected { background: %2; }"
        "#aeroPanel QListWidget#aeroInstances { background: transparent; border: none; padding: 0; }"
        "#aeroPanel QListWidget#aeroInstances::item { border: 2px solid transparent; border-radius: 12px; }"
        "#aeroPanel QListWidget#aeroInstances::item:selected { background: %2; border: 2px solid %1; }"
        "#aeroPanel QPushButton { background: rgba(255,255,255,18); color: #e8f0ff; border: 1px solid rgba(255,255,255,36);"
        " border-radius: 8px; padding: 4px; }"
        "#aeroPanel QPushButton:hover { background: rgba(255,255,255,34); border-color: rgba(255,255,255,70); }"
        "#aeroPanel QPushButton:pressed { background: rgba(255,255,255,48); }"
        "#aeroPanel QPushButton:focus { border: 1px solid %1; }"
        "#aeroPanel QToolButton#aeroNav { background: transparent; border: 2px solid transparent; border-radius: 8px; color: #93a7c6; font-size: 9px; padding: 0; }"
        "#aeroPanel QToolButton#aeroNav:hover { background: rgba(255,255,255,34); color: #e8f0ff; }"
        "#aeroPanel QToolButton#aeroNav:pressed { background: rgba(255,255,255,48); }"
        "#aeroPanel QToolButton#aeroNav:focus { border-color: %1; }"
        "#aeroPanel QScrollBar:horizontal { height: 6px; background: transparent; margin: 0; }"
        "#aeroPanel QScrollBar::handle:horizontal { background: rgba(147,167,198,120); border-radius: 3px; min-width: 20px; }"
        "#aeroPanel QScrollBar::add-line, #aeroPanel QScrollBar::sub-line { width: 0; }")
                      .arg(accent, accentSoft));
}

void AeroSidebar::showThemeMenu(const QPoint& pos)
{
    auto* theme = AeroTheme::instance();
    QMenu menu(this);
    auto* group = new QActionGroup(&menu);
    const auto names = theme->names();
    for (int i = 0; i < names.size(); ++i) {
        auto* action = menu.addAction(names[i]);
        action->setCheckable(true);
        action->setChecked(i == theme->preset());
        group->addAction(action);
        connect(action, &QAction::triggered, this, [theme, i] { theme->setPreset(i); });
    }
    menu.exec(pos);
}

void AeroSidebar::setSelectedId(const QString& id)
{
    m_selected = id;
    const QSignalBlocker blocker(m_instances);
    for (int i = 0; i < m_instances->count(); ++i) {
        auto* item = m_instances->item(i);
        const bool match = item->data(Qt::UserRole).toString() == id;
        item->setSelected(match);
        if (match)
            m_instances->scrollToItem(item);
    }
}

void AeroSidebar::reloadInstances()
{
    if (m_reloadPending)
        return;
    m_reloadPending = true;
    QTimer::singleShot(0, this, [this] {
        m_reloadPending = false;
        auto* list = APPLICATION->instances();
        m_instances->clear();
        for (int i = 0; i < list->count(); ++i) {
            auto* instance = list->at(i);
            auto* item = new QListWidgetItem(APPLICATION->icons()->getIcon(instance->iconKey()), QString());
            item->setToolTip(instance->name());
            item->setData(Qt::UserRole, instance->id());
            item->setSizeHint(QSize(48, 52));
            m_instances->addItem(item);
        }
        setSelectedId(m_selected);
    });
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
        const auto payload = reply->readAll();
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
        done(status, payload);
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
    api("GET", kFriendsUrl, {}, [this](int status, QByteArray body) {
        if (status == 200) {
            m_note->clear();
            showFriends(body);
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

void AeroSidebar::addRow(const QString& name, const QString& subtitle, const QList<QPair<QString, std::function<void()>>>& buttons)
{
    auto* row = new QWidget;
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(6, 4, 6, 4);
    auto* text = new QVBoxLayout;
    text->setSpacing(0);
    auto* title = new QLabel(name, row);
    title->setToolTip(name);
    title->setStyleSheet("font-weight: bold;");
    text->addWidget(title);
    if (!subtitle.isEmpty()) {
        auto* sub = new QLabel(subtitle, row);
        sub->setObjectName("aeroSub");
        text->addWidget(sub);
    }
    layout->addLayout(text, 1);
    for (const auto& [label, action] : buttons) {
        auto* button = new QPushButton(row);
        button->setIcon(QIcon(QString(":/aero/icons/%1.svg").arg(label)));
        button->setIconSize(QSize(16, 16));
        button->setToolTip(label == "check" ? tr("Accept") : tr("Remove"));
        button->setFixedSize(30, 28);
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QPushButton::clicked, this, action);
        layout->addWidget(button);
    }
    auto* item = new QListWidgetItem(m_friendList);
    item->setSizeHint(QSize(0, row->sizeHint().height() + 2));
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
        addRow(name, tr("Wants to be friends"),
               { { QStringLiteral("check"), [this, id] { friendAction("ADD", {}, id); } }, { QStringLiteral("x"), [this, id] { friendAction("REMOVE", {}, id); } } });
    }
    for (const auto& value : list({ "friends" })) {
        const auto [name, id] = read(value);
        addRow(name, {}, { { QStringLiteral("x"), [this, id] { friendAction("REMOVE", {}, id); } } });
    }
    for (const auto& value : list({ "outgoingRequests", "outgoingFriendRequests" })) {
        const auto [name, id] = read(value);
        addRow(name, tr("Request sent"), { { QStringLiteral("x"), [this, id] { friendAction("REMOVE", {}, id); } } });
    }
    m_friendsTitle->setText(tr("FRIENDS  (%1)").arg(m_friendList->count()));
    if (m_friendList->count() == 0)
        m_note->setText(tr("No friends yet."));
}
