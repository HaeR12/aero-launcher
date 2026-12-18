"""Usage: python apply.py <path to PrismLauncher source>"""
import pathlib, shutil, sys

root = pathlib.Path(sys.argv[1]) / "launcher"
here = pathlib.Path(__file__).parent / "files"

for name, marker in [("AeroHome.h", "glass"), ("AeroHome.cpp", "AeroGlass"), ("AeroHome.qml", "railMode"),
                     ("AeroSidebar.cpp", "m_rail"), ("AeroSidebar.h", "m_friendsTitle"), ("AeroGlass.cpp", "primaryButtonStyle"), ("AeroGlass.h", "addHoverGlow")]:
    path = here / name
    if not path.is_file() or marker not in path.read_text(encoding="utf-8"):
        sys.exit(f"files/{name} is missing or outdated. Upload the newest version into the 'files' folder.")


def patch(path, old, new, label):
    text = path.read_text(encoding="utf-8")
    if old not in text:
        sys.exit(f"Upstream changed: could not patch {label} in {path.name}. Nothing was modified for this step.")
    path.write_text(text.replace(old, new, 1), encoding="utf-8")


window = root / "ui" / "MainWindow.cpp"
cmake = root / "CMakeLists.txt"
skin = root / "ui" / "dialogs" / "skins" / "draw" / "SkinOpenGLWindow.cpp"

if "AeroHome" not in window.read_text(encoding="utf-8"):
    patch(window, '#include "MainWindow.h"',
          '#include "MainWindow.h"\n#include <QColor>\n#include <QMenu>\n#include <QTimer>\n#include <QToolButton>\n'
          '#include "ui/aero/AeroGlass.h"\n#include "ui/aero/AeroHome.h"\n#include "ui/aero/AeroSidebar.h"', "includes")

    # The default menu bar / toolbar must never come back (Alt key and settings changes used to show them).
    patch(window,
          '    ui->menuBar->setVisible(APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool());\n'
          '    ui->mainToolBar->setVisible(ui->menuBar->isNativeMenuBar() || !APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool());',
          '    ui->menuBar->setVisible(false);\n    ui->mainToolBar->setVisible(false);', "updateMainToolBar")
    patch(window, "        ui->menuBar->setVisible(!ui->menuBar->isVisible());",
          "        QMainWindow::keyReleaseEvent(event);", "Alt key menu toggle")

    patch(window, "ui->horizontalLayout->addWidget(view);", """ui->horizontalLayout->addWidget(view);
        AeroGlass::install();
        view->hide();
        auto* aeroSide = new AeroSidebar(ui->centralWidget);
        auto* aeroRail = aeroSide->rail();
        auto* aeroHome = new AeroHome("content", ui->centralWidget);
        aeroSide->setFixedWidth(384);
        ui->horizontalLayout->addWidget(aeroSide);
        ui->horizontalLayout->addWidget(aeroHome, 1);
        for (auto* home : { aeroRail, aeroHome }) {
            connect(home, &AeroHome::addInstanceRequested, ui->actionAddInstance, &QAction::trigger);
            connect(home, &AeroHome::settingsRequested, ui->actionSettings, &QAction::trigger);
            connect(home, &AeroHome::selectRequested, this, &MainWindow::setSelectedInstanceById);
            connect(home, &AeroHome::navigationRequested, this, [this](const QString& what, const QPoint& pos) {
                if (what == "add") {
                    ui->actionAddInstance->trigger();
                } else if (what == "settings") {
                    ui->actionSettings->trigger();
                } else if (what == "folders") {
                    ui->foldersMenu->exec(pos);
                } else if (what == "accounts") {
                    if (auto* menu = ui->actionAccountsButton->menu())
                        menu->exec(pos);
                } else if (what == "help") {
                    if (auto* menu = ui->actionHelpButton->menu())
                        menu->exec(pos);
                } else if (what == "menu") {
                    QMenu all(this);
                    for (auto* action : ui->menuBar->actions())
                        all.addAction(action);
                    all.exec(pos);
                }
            });
        }
        auto syncSelection = [aeroRail, aeroHome](const QModelIndex& current) {
            const QString id = current.isValid() ? current.data(InstanceList::InstanceIDRole).toString() : QString();
            aeroRail->setSelectedId(id);
            aeroHome->setSelectedId(id);
        };
        connect(view->selectionModel(), &QItemSelectionModel::currentChanged, this,
                [syncSelection](const QModelIndex& current) { syncSelection(current); });
        syncSelection(view->selectionModel()->currentIndex());
        // The Launch button lives inside a WideBar wrapper, so it is found by text first and by position as a fallback.
        auto styleLaunch = [this] {
            const QString text = ui->actionLaunchInstance->text();
            const auto buttons = ui->instanceToolBar->findChildren<QToolButton*>();
            QToolButton* target = nullptr;
            for (auto* button : buttons)
                if (!button->objectName().startsWith("qt_") && !text.isEmpty() && button->text() == text) {
                    target = button;
                    break;
                }
            if (!target)
                for (auto* button : buttons)
                    if (!button->objectName().startsWith("qt_")) {
                        target = button;
                        break;
                    }
            if (!target || target->property("aeroPrimary").toBool())
                return;
            target->setProperty("aeroPrimary", true);
            target->setStyleSheet(AeroGlass::primaryButtonStyle());
            AeroGlass::addHoverGlow(target, QColor("#1f7bf2"));
        };
        connect(ui->actionLaunchInstance, &QAction::changed, this, styleLaunch);
        QTimer::singleShot(0, this, styleLaunch);
        QTimer::singleShot(600, this, styleLaunch);""", "main layout")

if "AeroGlass" not in cmake.read_text(encoding="utf-8"):
    with cmake.open("a", encoding="utf-8") as out:
        out.write("""
# Aero Launcher home screen and glass theme
find_package(Qt6 REQUIRED COMPONENTS Quick QuickWidgets QuickControls2)
target_sources(Launcher_logic PRIVATE ui/aero/AeroHome.cpp ui/aero/AeroSidebar.cpp ui/aero/AeroGlass.cpp ui/aero/aero.qrc)
set_target_properties(Launcher_logic PROPERTIES AUTOMOC ON AUTORCC ON)
target_link_libraries(Launcher_logic Qt6::Quick Qt6::QuickWidgets Qt6::QuickControls2)
""")

# Flat, theme-matched background for the 3D skin viewer instead of the blue chessboard.
patch(skin, "isWhite ? white : black", "baseColor", "chessboard colours")
patch(skin, "glClearColor(0, 0, 1, 1);", "glClearColor(m_baseColor.redF(), m_baseColor.greenF(), m_baseColor.blueF(), 1);", "clear colour")

target = root / "ui" / "aero"
target.mkdir(exist_ok=True)
for f in here.iterdir():
    if f.is_file():
        shutil.copy(f, target / f.name)
(target / "aero.qrc").write_text('<RCC><qresource prefix="/aero"><file>AeroHome.qml</file></qresource></RCC>\n')
print("Aero UI applied.")
