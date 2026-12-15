"""Usage: python apply.py <path to PrismLauncher source>"""
import pathlib, shutil, sys

root = pathlib.Path(sys.argv[1]) / "launcher"
here = pathlib.Path(__file__).parent / "files"
for name, marker in [("AeroHome.h", "addInstanceRequested"), ("AeroHome.cpp", "IconProvider"), ("AeroHome.qml", "Continue playing")]:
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
    code = code.replace(include, include + '\n#include "ui/aero/AeroHome.h"', 1)
    code = code.replace(anchor, anchor + "\n        view->hide();\n        auto* aeroHome = new AeroHome(ui->centralWidget);\n        ui->horizontalLayout->addWidget(aeroHome);\n        connect(aeroHome, &AeroHome::addInstanceRequested, ui->actionAddInstance, &QAction::trigger);\n        connect(aeroHome, &AeroHome::settingsRequested, ui->actionSettings, &QAction::trigger);", 1)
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
target_sources(Launcher_logic PRIVATE ui/aero/AeroHome.cpp ui/aero/aero.qrc)
set_target_properties(Launcher_logic PROPERTIES AUTOMOC ON AUTORCC ON)
target_link_libraries(Launcher_logic Qt6::Quick Qt6::QuickWidgets Qt6::QuickControls2)
""")
print("Aero home screen applied.")
