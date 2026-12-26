cmake_minimum_required(VERSION 3.16)

project(MagiContract VERSION 1.1.0 LANGUAGES CXX)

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

# WIN32: pe Windows, aplicația este program cu fereastră, fără consolă. Pe Linux nu are efect.
add_executable(MagiContract WIN32 src/main.cpp)
target_link_libraries(MagiContract PRIVATE magicui)
target_compile_definitions(MagiContract PRIVATE MAGIC_TEMPLATES_DIR="${MAGIC_TEMPLATES_PATH}")
# Pictograma aplicației: resources/icons/magicontract.png. Dacă fișierul lipsește, aplicația
# se construiește fără ea, iar pictograma nu se instalează.
set(MAGIC_ICON_FILE "${CMAKE_SOURCE_DIR}/resources/icons/magicontract.png")
set(MAGIC_HAS_ICON OFF)
if(EXISTS "${MAGIC_ICON_FILE}")
    set(MAGIC_HAS_ICON ON)
    qt_add_resources(MagiContract magic_resources FILES resources/magicontract.qrc)
    target_compile_definitions(MagiContract PRIVATE MAGIC_HAS_ICON)
endif()
# Pe Windows, pictograma executabilului vine din resources/magicontract.rc (fișierul .ico).
if(WIN32)
    target_sources(MagiContract PRIVATE resources/magicontract.rc)
endif()

# Instalare: executabilul și clauzele din templates/, care ajung în share/MagiContract/templates.
# Pe Linux se adaugă lansatorul din meniu și pictograma. Pe Windows, Qt pune DLL-urile în bin/
# și pluginurile în share/qt6/plugins, iar bin/qt.conf îi spune aplicației unde sunt.
# Rulare: cmake --install build --prefix <folder>
include(GNUInstallDirs)
install(TARGETS MagiContract RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY templates/ DESTINATION ${CMAKE_INSTALL_DATADIR}/MagiContract/templates
        FILES_MATCHING PATTERN "*.txt")
if(UNIX AND NOT APPLE)
    install(FILES packaging/magicontract.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    if(MAGIC_HAS_ICON)
        install(FILES "${MAGIC_ICON_FILE}" DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
                RENAME magicontract.png)
    endif()
endif()
if(WIN32)
    qt_generate_deploy_app_script(TARGET MagiContract OUTPUT_SCRIPT magic_deploy_script
                                  NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT "${magic_deploy_script}")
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
# Toate testele rulează fără ecran (offscreen). Fără asta, testele care folosesc QTextDocument sau
# QPrinter cer un server grafic, deci pică pe un Linux fără ecran, de exemplu într-un container.
set(MAGIC_ALL_TESTS templateengine textfile clauselibrary template contract contracthtml pdfexporter
    variablehighlighter databasemanager backupmanager recentfiles party variablesform mainwindow
    partypanel modelarendare install_layout)
set_tests_properties(${MAGIC_ALL_TESTS} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# Pe Windows, testele găsesc DLL-urile Qt: folderul bin al Qt intră în față în PATH, indiferent de shell.
if(WIN32)
    get_filename_component(MAGIC_QT_BIN_DIR "${Qt6_DIR}/../../../bin" ABSOLUTE)
    set_tests_properties(${MAGIC_ALL_TESTS} PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${MAGIC_QT_BIN_DIR}")
endif()
# Dacă un dialog rămâne deschis, testul de interfață se oprește după 30 de secunde, în loc să blocheze totul.
set_tests_properties(variablesform mainwindow partypanel pdfexporter variablehighlighter PROPERTIES
    TIMEOUT 30)

# Pachete. Rulare din folderul build: cpack. Pe Windows se creează MagiContract-<versiune>-win64.exe
# (instalator NSIS). Pe Ubuntu și Debian se creează magicontract_<versiune>_<arhitectură>.deb.
set(CPACK_PACKAGE_NAME "MagiContract")
set(CPACK_PACKAGE_VENDOR "BogdanM")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Generarea contractelor din clauze reutilizabile")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "MagiContract")
set(CPACK_PACKAGE_EXECUTABLES "MagiContract" "MagiContract")
if(WIN32)
    set(CPACK_GENERATOR "NSIS")
    set(CPACK_NSIS_DISPLAY_NAME "MagiContract")
    set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\MagiContract.exe")
    set(CPACK_NSIS_MUI_ICON "${CMAKE_SOURCE_DIR}/resources/icons/magicontract.ico")
    set(CPACK_NSIS_MUI_UNIICON "${CMAKE_SOURCE_DIR}/resources/icons/magicontract.ico")
    set(CPACK_NSIS_MODIFY_PATH OFF)
elseif(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR "DEB")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "BogdanM <bogdan.gaming2007@gmail.com>")
    set(CPACK_DEBIAN_PACKAGE_SECTION "office")
    set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://github.com/bogdim07/MagiContract")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6sql6-sqlite")
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "fonts-liberation")
    # Numele după convenția Debian: magicontract_1.1.0_amd64.deb.
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
endif()
include(CPack)
