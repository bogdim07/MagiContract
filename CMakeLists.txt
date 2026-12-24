cmake_minimum_required(VERSION 3.16)

project(MagicContract VERSION 1.0.0 LANGUAGES CXX)

# Standardul C++ folosit în tot proiectul.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt generează automat codul pentru semnale și sloturi (MOC) și pentru fișierele .ui (UIC).
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

# Widgets: ferestre și butoane. Sql: baza SQLite a șabloanelor. Test: teste automate.
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Test PrintSupport)

# Folderul cu clauzele din proiect. Aplicația și testele îl citesc de aici.
set(MAGIC_TEMPLATES_PATH "${CMAKE_SOURCE_DIR}/templates")
# Clauze de test (nu sunt contractul real). Testele de bibliotecă și de interfață le citesc de aici.
set(MAGIC_FIXTURES_PATH "${CMAKE_SOURCE_DIR}/tests/fixtures/clauses")

# Logica aplicației, fără interfață: șabloane, contracte, fișiere, baza de date.
# Aplicația și testele folosesc același cod.
add_library(magiccore STATIC
    src/core/Timestamp.h
    src/core/Timestamp.cpp
    src/core/TextFile.h
    src/core/TextFile.cpp
    src/core/TemplateEngine.h
    src/core/TemplateEngine.cpp
    src/core/Clause.h
    src/core/ClauseLibrary.h
    src/core/ClauseLibrary.cpp
    src/core/SavedClient.h
    src/core/SavedClient.cpp
    src/core/Contract.h
    src/core/Contract.cpp
    src/core/ContractHtml.h
    src/core/ContractHtml.cpp
    src/core/PdfExporter.h
    src/core/PdfExporter.cpp
    src/core/Template.h
    src/core/Template.cpp
    src/core/DatabaseManager.h
    src/core/DatabaseManager.cpp
    src/core/BackupManager.h
    src/core/BackupManager.cpp
    src/core/RecentFiles.h
    src/core/RecentFiles.cpp
    src/core/Party.h
    src/core/Party.cpp
    src/core/PartyFile.h
    src/core/PartyFile.cpp
)
target_include_directories(magiccore PUBLIC src)
target_link_libraries(magiccore PUBLIC Qt6::Core Qt6::Sql Qt6::Gui Qt6::PrintSupport)

# Interfața Qt, separată de executabil ca să o poată porni și testele.
add_library(magicui STATIC
    src/ui/VariablesForm.h
    src/ui/VariablesForm.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/VariableHighlighter.h
    src/ui/VariableHighlighter.cpp
    src/ui/PartyPanel.h
    src/ui/PartyPanel.cpp
    src/ui/ContractDialog.h
    src/ui/ContractDialog.cpp
)
target_link_libraries(magicui PUBLIC magiccore Qt6::Widgets)

add_executable(MagicContract src/main.cpp)
target_link_libraries(MagicContract PRIVATE magicui)
target_compile_definitions(MagicContract PRIVATE MAGIC_TEMPLATES_DIR="${MAGIC_TEMPLATES_PATH}")
# Pictograma aplicației: resources/icons/magicontract.png. Dacă fișierul lipsește, aplicația
# se construiește fără ea, iar pictograma nu se instalează.
set(MAGIC_ICON_FILE "${CMAKE_SOURCE_DIR}/resources/icons/magicontract.png")
set(MAGIC_HAS_ICON OFF)
if(EXISTS "${MAGIC_ICON_FILE}")
    set(MAGIC_HAS_ICON ON)
    qt_add_resources(MagicContract magic_resources FILES resources/magicontract.qrc)
    target_compile_definitions(MagicContract PRIVATE MAGIC_HAS_ICON)
endif()
# Instalare (Linux): executabilul, lansatorul din meniu și pictograma. Rulare: cmake --install build --prefix ~/.local
include(GNUInstallDirs)
install(TARGETS MagicContract RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/magicontract.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
if(MAGIC_HAS_ICON)
    install(FILES "${MAGIC_ICON_FILE}" DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
            RENAME magicontract.png)
endif()

# Teste automate. Rulare: cmake --build build && ctest --test-dir build --output-on-failure
enable_testing()

add_executable(test_templateengine tests/tst_templateengine.cpp)
target_link_libraries(test_templateengine PRIVATE magiccore Qt6::Test)
add_test(NAME templateengine COMMAND test_templateengine)

add_executable(test_textfile tests/tst_textfile.cpp)
target_link_libraries(test_textfile PRIVATE magiccore Qt6::Test)
add_test(NAME textfile COMMAND test_textfile)

add_executable(test_clauselibrary tests/tst_clauselibrary.cpp)
target_link_libraries(test_clauselibrary PRIVATE magiccore Qt6::Test)
# Testul citește clauzele de test din tests/fixtures/clauses.
target_compile_definitions(test_clauselibrary PRIVATE MAGIC_TEMPLATES_DIR="${MAGIC_FIXTURES_PATH}")
add_test(NAME clauselibrary COMMAND test_clauselibrary)

add_executable(test_template tests/tst_template.cpp)
target_link_libraries(test_template PRIVATE magiccore Qt6::Test)
add_test(NAME template COMMAND test_template)

add_executable(test_contract tests/tst_contract.cpp)
target_link_libraries(test_contract PRIVATE magiccore Qt6::Test)
add_test(NAME contract COMMAND test_contract)
add_executable(test_contracthtml tests/tst_contracthtml.cpp)
target_link_libraries(test_contracthtml PRIVATE magiccore Qt6::Test)
add_test(NAME contracthtml COMMAND test_contracthtml)
add_executable(test_pdfexporter tests/tst_pdfexporter.cpp)
target_link_libraries(test_pdfexporter PRIVATE magiccore Qt6::Test)
add_test(NAME pdfexporter COMMAND test_pdfexporter)
add_executable(test_variablehighlighter tests/tst_variablehighlighter.cpp)
target_link_libraries(test_variablehighlighter PRIVATE magicui Qt6::Test)
add_test(NAME variablehighlighter COMMAND test_variablehighlighter)

add_executable(test_databasemanager tests/tst_databasemanager.cpp)
target_link_libraries(test_databasemanager PRIVATE magiccore Qt6::Test)
add_test(NAME databasemanager COMMAND test_databasemanager)

add_executable(test_backupmanager tests/tst_backupmanager.cpp)
target_link_libraries(test_backupmanager PRIVATE magiccore Qt6::Test)
add_test(NAME backupmanager COMMAND test_backupmanager)

add_executable(test_recentfiles tests/tst_recentfiles.cpp)
target_link_libraries(test_recentfiles PRIVATE magiccore Qt6::Test)
add_test(NAME recentfiles COMMAND test_recentfiles)
add_executable(test_party tests/tst_party.cpp)
target_link_libraries(test_party PRIVATE magiccore Qt6::Test)
add_test(NAME party COMMAND test_party)

add_executable(test_variablesform tests/tst_variablesform.cpp)
target_link_libraries(test_variablesform PRIVATE magicui Qt6::Test)
add_test(NAME variablesform COMMAND test_variablesform)

add_executable(test_mainwindow tests/tst_mainwindow.cpp)
target_link_libraries(test_mainwindow PRIVATE magicui Qt6::Test)
target_compile_definitions(test_mainwindow PRIVATE MAGIC_TEMPLATES_DIR="${MAGIC_FIXTURES_PATH}")
add_test(NAME mainwindow COMMAND test_mainwindow)
add_executable(test_partypanel tests/tst_partypanel.cpp)
target_link_libraries(test_partypanel PRIVATE magicui Qt6::Test)
add_test(NAME partypanel COMMAND test_partypanel)
# Modelul real din templates/: conținut, variabile și un contract completat cap-coadă.
add_executable(test_modelarendare tests/tst_modelarendare.cpp)
target_link_libraries(test_modelarendare PRIVATE magiccore Qt6::Test)
target_compile_definitions(test_modelarendare PRIVATE MAGIC_TEMPLATES_DIR="${MAGIC_TEMPLATES_PATH}")
add_test(NAME modelarendare COMMAND test_modelarendare)

# Instalarea pune executabilul, lansatorul și pictograma în locurile așteptate.
add_test(NAME install_layout COMMAND ${CMAKE_COMMAND}
    -DBUILD_DIR=${CMAKE_BINARY_DIR} -DPREFIX=${CMAKE_BINARY_DIR}/install_check -DHAS_ICON=${MAGIC_HAS_ICON}
    -P ${CMAKE_SOURCE_DIR}/tests/check_install.cmake)
# Testele de interfață rulează fără ecran (offscreen). Dacă un dialog rămâne deschis,
# testul se oprește după 30 de secunde, în loc să blocheze totul.
set_tests_properties(variablesform mainwindow partypanel pdfexporter variablehighlighter PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    TIMEOUT 30)
