"""Usage: python apply.py <path to PrismLauncher source>"""
import pathlib, shutil, sys

root = pathlib.Path(sys.argv[1]) / "launcher"
here = pathlib.Path(__file__).parent / "files"
for name, marker in [("AeroHome.h", "navigationRequested"), ("AeroHome.cpp", "m_part(part)"), ("AeroHome.qml", "aero.navigate"), ("AeroSidebar.cpp", "friendAction"), ("AeroSidebar.h", "m_changedConn")]:
    path = here / name
    if not path.is_file() or marker not in path.read_text(encoding="utf-8"):
        sys.exit(f"files/{name} is missing or outdated. Upload the newest version into the 'files' folder.")
window = root / "ui" / "MainWindow.cpp"
cmake = root / "CMakeLists.txt"

code = window.read_text(encoding="utf-8")
anchor = "ui->horizontalLayout->addWidget(view);"
include = '#include "MainWindow.h"'
if "AeroHome" not in code:
    if anchor not in code or include not in code:
        sys.exit("MainWindow.cpp has changed; nothing was modified.")
    code = code.replace(include, include + '\n#include <QMenu>\n#include <QTimer>\n#include "ui/aero/AeroHome.h"\n#include "ui/aero/AeroSidebar.h"', 1)
    patch = """
        view->hide();
        auto* aeroRail = new AeroHome("rail", ui->centralWidget);
        auto* aeroSide = new AeroSidebar(ui->centralWidget);
        auto* aeroHome = new AeroHome("content", ui->centralWidget);
        aeroRail->setFixedWidth(96);
        aeroSide->setFixedWidth(300);
        ui->horizontalLayout->addWidget(aeroRail);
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
        QTimer::singleShot(0, this, [this] {
            ui->menuBar->hide();
            ui->mainToolBar->hide();
            if (auto* launch = ui->instanceToolBar->widgetForAction(ui->actionLaunchInstance))
                launch->setStyleSheet(
                    "QToolButton { background: #1f7bf2; color: white; font-weight: bold; border: 1px solid #5aa2ff; border-radius: 8px; }"
                    "QToolButton:hover { background: #3b8cff; }"
                    "QToolButton:disabled { background: #1c3558; color: #6f87a8; border-color: #2a4a75; }");
        });"""
    code = code.replace(anchor, anchor + patch, 1)
    window.write_text(code, encoding="utf-8")

target = root / "ui" / "aero"
target.mkdir(exist_ok=True)
for f in here.iterdir():
    shutil.copy(f, target / f.name)
(target / "aero.qrc").write_text('<RCC><qresource prefix="/aero"><file>AeroHome.qml</file></qresource></RCC>\n')

if "ui/aero/" not in cmake.read_text(encoding="utf-8"):
    with cmake.open("a", encoding="utf-8") as out:
        out.write("""
# Aero Launcher home screen
find_package(Qt6 REQUIRED COMPONENTS Quick QuickWidgets QuickControls2)
target_sources(Launcher_logic PRIVATE ui/aero/AeroHome.cpp ui/aero/AeroSidebar.cpp ui/aero/aero.qrc)
set_target_properties(Launcher_logic PROPERTIES AUTOMOC ON AUTORCC ON)
target_link_libraries(Launcher_logic Qt6::Quick Qt6::QuickWidgets Qt6::QuickControls2)
""")
print("Aero home screen applied.")
