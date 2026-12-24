cmake_minimum_required(VERSION 3.16)

project(MagicContract VERSION 0.2.0 LANGUAGES CXX)

# Standardul C++ folosit în tot proiectul.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt generează automat codul pentru semnale și sloturi (MOC) și pentru fișierele .ui (UIC).
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

# Widgets: ferestre și butoane. Test: modulul Qt Test pentru teste automate.
find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

# Logica aplicației, fără interfață: șabloane, documente, fișiere.
# Aplicația și testele folosesc același cod.
add_library(magiccore STATIC
    src/core/TemplateEngine.h
    src/core/TemplateEngine.cpp
    src/core/Document.h
    src/core/Document.cpp
)
target_include_directories(magiccore PUBLIC src)
target_link_libraries(magiccore PUBLIC Qt6::Core)

# Interfața Qt, separată de executabil ca să o poată porni și testele.
add_library(magicui STATIC
    src/ui/VariablesForm.h
    src/ui/VariablesForm.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
)
target_link_libraries(magicui PUBLIC magiccore Qt6::Widgets)

add_executable(MagicContract src/main.cpp)
target_link_libraries(MagicContract PRIVATE magicui)

# Teste automate. Rulare: cmake --build build && ctest --test-dir build --output-on-failure
enable_testing()

add_executable(test_templateengine tests/tst_templateengine.cpp)
target_link_libraries(test_templateengine PRIVATE magiccore Qt6::Test)
add_test(NAME templateengine COMMAND test_templateengine)

add_executable(test_document tests/tst_document.cpp)
target_link_libraries(test_document PRIVATE magiccore Qt6::Test)
add_test(NAME document COMMAND test_document)

add_executable(test_variablesform tests/tst_variablesform.cpp)
target_link_libraries(test_variablesform PRIVATE magicui Qt6::Test)
add_test(NAME variablesform COMMAND test_variablesform)

add_executable(test_mainwindow tests/tst_mainwindow.cpp)
target_link_libraries(test_mainwindow PRIVATE magicui Qt6::Test)
add_test(NAME mainwindow COMMAND test_mainwindow)

# Testele de interfață rulează fără ecran (offscreen). Dacă un dialog rămâne deschis,
# testul se oprește după 30 de secunde, în loc să blocheze totul.
set_tests_properties(variablesform mainwindow PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    TIMEOUT 30)
