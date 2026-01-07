# Minimalna wymagana wersja CMake
cmake_minimum_required(VERSION 3.16)

# Nazwa projektu
project(WildfireSimulation VERSION 1.0)

# Użyj C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Znajdź pakiet Qt6
find_package(Qt6 COMPONENTS Core Gui Widgets REQUIRED)

# Definicja podfolderów (względem głównego katalogu projektu)
set(SRC_MODELS_DIR src/Models)
set(SRC_VIEWS_DIR src/Views)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# --- Pliki Źródłowe ---
set(PROJECT_SOURCES
    main.cpp
    ${SRC_MODELS_DIR}/Cell.cpp
    ${SRC_MODELS_DIR}/SimulationModel.cpp
    ${SRC_MODELS_DIR}/FirePropagation.cpp
    ${SRC_VIEWS_DIR}/MainWindow.cpp
    ${SRC_VIEWS_DIR}/DataInputWidget.cpp
    ${SRC_VIEWS_DIR}/SimulationView.cpp
    ${SRC_VIEWS_DIR}/ResultsWidget.cpp
)

# --- Pliki Nagłówkowe ---
set(PROJECT_HEADERS
    ${SRC_MODELS_DIR}/Cell.h
    ${SRC_MODELS_DIR}/SimulationModel.h
    ${SRC_MODELS_DIR}/FirePropagation.h
    ${SRC_VIEWS_DIR}/MainWindow.h
    ${SRC_VIEWS_DIR}/DataInputWidget.h
    ${SRC_VIEWS_DIR}/SimulationView.h
    ${SRC_VIEWS_DIR}/ResultsWidget.h
)

# --- Pliki Interfejsu (UI) ---
set(PROJECT_FORMS
    ${SRC_VIEWS_DIR}/MainWindow.ui
    ${SRC_VIEWS_DIR}/DataInputWidget.ui
    ${SRC_VIEWS_DIR}/ResultsWidget.ui
)

# ==========================================================
# KROK 1: ZDEFINIOWANIE CELU KOMPILACJI (EXECUTABLE)
# (Ten krok musi być PRZED konfiguracją tego celu)
# ==========================================================
qt_add_executable(${PROJECT_NAME}
    ${PROJECT_SOURCES}
    ${PROJECT_HEADERS}
    ${PROJECT_FORMS}
    src/Views/DataInputWidget.ui src/Views/MainWindow.ui src/Views/ResultsWidget.ui
    src/Models/DataStructures.h
)


# ==========================================================
# KROK 2: KONFIGUROWANIE CELU (Dodatkowe Wymagania)
# ==========================================================

# 1. Dodaj foldery nagłówków (usuwa błąd "Cannot specify include directories...")
target_include_directories(${PROJECT_NAME} PRIVATE
    ${SRC_MODELS_DIR}
    ${SRC_VIEWS_DIR}
)

# 2. Linkowanie bibliotek Qt
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

# 3. Wymagane funkcje C++17
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_17)
