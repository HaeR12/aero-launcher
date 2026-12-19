"""Usage: python apply.py <path to PrismLauncher source>"""
import pathlib, shutil, sys

src = pathlib.Path(sys.argv[1])
root = src / "launcher"
here = pathlib.Path(__file__).parent / "files"

for name, marker in [("AeroHome.h", "navigationRequested"), ("AeroHome.cpp", "AeroTheme"), ("AeroHome.qml", "theme.accent"),
                     ("AeroSidebar.cpp", "applyStyle"), ("AeroSidebar.h", "m_instances"), ("AeroGlass.cpp", "reapplyTheme"),
                     ("AeroGlass.h", "markPrimary"), ("AeroTheme.cpp", "kPresets"), ("AeroTheme.h", "windowStyle")]:
    path = here / name
    if not path.is_file() or marker not in path.read_text(encoding="utf-8"):
        sys.exit(f"files/{name} is missing or outdated. Upload the newest version into the 'files' folder.")
for folder in ("icons/prism", "icons/ui", "brand"):
    if not (here / folder).is_dir():
        sys.exit(f"files/{folder} is missing. Upload the whole 'files' folder.")


def patch(path, old, new, label, required=True):
    text = path.read_text(encoding="utf-8")
    if old not in text:
        if required:
            sys.exit(f"Upstream changed: could not patch {label} in {path.name}.")
        print(f"warning: skipped {label}")
        return
    path.write_text(text.replace(old, new, 1), encoding="utf-8")


window = root / "ui" / "MainWindow.cpp"
cmake = root / "CMakeLists.txt"
skin = root / "ui" / "dialogs" / "skins" / "draw" / "SkinOpenGLWindow.cpp"

# ---------------------------------------------------------------- main window
if "AeroHome" not in window.read_text(encoding="utf-8"):
    patch(window, '#include "MainWindow.h"',
          '#include "MainWindow.h"\n#include <QColor>\n#include <QMenu>\n#include <QTimer>\n#include <QToolButton>\n'
          '#include "ui/aero/AeroGlass.h"\n#include "ui/aero/AeroHome.h"\n#include "ui/aero/AeroSidebar.h"\n#include "ui/aero/AeroTheme.h"', "includes")
    # The default menu bar / toolbar must never come back (Alt key and settings changes used to show them).
    patch(window,
          '    ui->menuBar->setVisible(APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool());\n'
          '    ui->mainToolBar->setVisible(ui->menuBar->isNativeMenuBar() || !APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool());',
          '    ui->menuBar->setVisible(false);\n    ui->mainToolBar->setVisible(false);', "updateMainToolBar")
    patch(window, "        ui->menuBar->setVisible(!ui->menuBar->isVisible());", "        QMainWindow::keyReleaseEvent(event);", "Alt key menu toggle")
    patch(window, "ui->horizontalLayout->addWidget(view);", """ui->horizontalLayout->addWidget(view);
        AeroGlass::install();
        view->hide();
        auto* aeroSide = new AeroSidebar(ui->centralWidget);
        auto* aeroHome = new AeroHome(ui->centralWidget);
        aeroSide->setFixedWidth(384);
        ui->horizontalLayout->addWidget(aeroSide);
        ui->horizontalLayout->addWidget(aeroHome, 1);
        connect(aeroHome, &AeroHome::addInstanceRequested, ui->actionAddInstance, &QAction::trigger);
        connect(aeroHome, &AeroHome::settingsRequested, ui->actionSettings, &QAction::trigger);
        connect(aeroHome, &AeroHome::selectRequested, this, &MainWindow::setSelectedInstanceById);
        connect(aeroSide, &AeroSidebar::selectRequested, this, &MainWindow::setSelectedInstanceById);
        connect(aeroSide, &AeroSidebar::navigationRequested, this, [this](const QString& what, const QPoint& pos) {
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
        auto syncSelection = [aeroSide, aeroHome](const QModelIndex& current) {
            const QString id = current.isValid() ? current.data(InstanceList::InstanceIDRole).toString() : QString();
            aeroSide->setSelectedId(id);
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
            AeroGlass::markPrimary(target);
            AeroGlass::addHoverGlow(target, AeroTheme::instance()->accent());
        };
        connect(ui->actionLaunchInstance, &QAction::changed, this, styleLaunch);
        QTimer::singleShot(0, this, styleLaunch);
        QTimer::singleShot(600, this, styleLaunch);""", "main layout")

# ---------------------------------------------------------------- build system and resources
target = root / "ui" / "aero"
target.mkdir(exist_ok=True)
for f in here.iterdir():
    if f.is_file():
        shutil.copy(f, target / f.name)
shutil.copytree(here / "icons", target / "icons", dirs_exist_ok=True)

ui_icons = sorted(p.name for p in (here / "icons" / "ui").glob("*.svg"))
prism_icons = sorted(p.name for p in (here / "icons" / "prism").glob("*.svg"))
(target / "aero.qrc").write_text('<RCC><qresource prefix="/aero">\n<file>AeroHome.qml</file>\n'
                                 + "".join(f'<file alias="icons/{n}">icons/ui/{n}</file>\n' for n in ui_icons) + "</qresource></RCC>\n")
(target / "index.theme").write_text("[Icon Theme]\nName=Aero\nComment=Aero Launcher icons (Tabler Icons, MIT)\nInherits=breeze_dark\nDirectories=scalable\n\n"
                                    "[scalable]\nSize=48\nType=Scalable\nMinSize=16\nMaxSize=256\n")
(target / "aero_icons.qrc").write_text('<RCC><qresource prefix="/icons/aero">\n<file>index.theme</file>\n'
                                       + "".join(f'<file alias="scalable/{n}">icons/prism/{n}</file>\n' for n in prism_icons) + "</qresource></RCC>\n")

if "aero_icons.qrc" not in cmake.read_text(encoding="utf-8"):
    with cmake.open("a", encoding="utf-8") as out:
        out.write("""
# Aero Launcher home screen, theme and icons
find_package(Qt6 REQUIRED COMPONENTS Quick QuickWidgets QuickControls2)
target_sources(Launcher_logic PRIVATE ui/aero/AeroHome.cpp ui/aero/AeroSidebar.cpp ui/aero/AeroGlass.cpp ui/aero/AeroTheme.cpp
    ui/aero/aero.qrc ui/aero/aero_icons.qrc)
set_target_properties(Launcher_logic PROPERTIES AUTOMOC ON AUTORCC ON)
target_link_libraries(Launcher_logic Qt6::Quick Qt6::QuickWidgets Qt6::QuickControls2)
""")

patch(root / "ui" / "themes" / "ThemeManager.h", '"flat_white", "multimc"};', '"flat_white", "multimc", "aero"};', "built-in icon theme list")
patch(root / "main.cpp", "Q_INIT_RESOURCE(breeze_dark);", "Q_INIT_RESOURCE(breeze_dark);\n            Q_INIT_RESOURCE(aero_icons);", "icon resource init")
patch(root / "Application.cpp", 'm_settings->registerSetting("IconTheme", QString());', 'm_settings->registerSetting("IconTheme", QString("aero"));', "default icon theme")

# Flat, theme-matched background for the 3D skin viewer instead of the blue chessboard.
patch(skin, "isWhite ? white : black", "baseColor", "chessboard colours")
patch(skin, "glClearColor(0, 0, 1, 1);", "glClearColor(m_baseColor.redF(), m_baseColor.greenF(), m_baseColor.blueF(), 1);", "clear colour")

# ---------------------------------------------------------------- branding
info = src / "program_info"
branding = info / "CMakeLists.txt"
patch(branding, 'set(Launcher_CommonName "PrismLauncher")', 'set(Launcher_CommonName "AeroLauncher")', "common name")
patch(branding, 'set(Launcher_DisplayName "Prism Launcher")', 'set(Launcher_DisplayName "Aero Launcher")', "display name")
patch(branding, 'set(Launcher_Authors "MultiMC & Prism Launcher Contributors")',
      'set(Launcher_Authors "Aero Launcher (based on MultiMC & Prism Launcher Contributors)")', "authors")
patch(branding, 'set(Launcher_Copyright "© 2022-2026', 'set(Launcher_Copyright "© 2026 Aero Launcher\\\\n© 2022-2026', "copyright", required=False)
brand = here / "brand"
shutil.copy(brand / "aerolauncher.ico", info / "prismlauncher.ico")
shutil.copy(brand / "aero-launcher.svg", info / "org.prismlauncher.PrismLauncher.svg")
shutil.copy(brand / "aero-launcher.svg", root / "resources" / "multimc" / "scalable" / "launcher.svg")
shutil.copy(brand / "aero-launcher-512.png", info / "org.prismlauncher.PrismLauncher_256.png")
soft = [(root / "ui" / "MainWindow.cpp", "Prism Launcher currently only", "Aero Launcher currently only"),
        (root / "ui" / "setupwizard" / "JavaWizardPage.cpp", "if Prism Launcher should", "if Aero Launcher should"),
        (root / "ui" / "pages" / "global" / "LauncherPage.ui", "Folder where Prism Launcher stores", "Folder where Aero Launcher stores"),
        (root / "ui" / "pages" / "modplatform" / "flame" / "FlamePage.ui", "tools like Prism Launcher", "tools like Aero Launcher")]
for path, old, new in soft:
    patch(path, old, new, f"text in {path.name}", required=False)

print("Aero UI applied.")
