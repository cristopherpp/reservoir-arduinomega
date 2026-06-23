cmake_minimum_required(VERSION 3.20)

project(ReservorioInteligente VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets SerialPort)

qt_add_executable(ReservorioInteligente
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/FlowLayout.h
    src/FlowLayout.cpp
    src/TelemetrySample.h
    src/ReservoirMath.h
    src/ReservoirMath.cpp
    src/SerialTelemetryClient.h
    src/SerialTelemetryClient.cpp
    src/ReservoirViewWidget.h
    src/ReservoirViewWidget.cpp
    src/SparklineWidget.h
    src/SparklineWidget.cpp
    src/MetricCard.h
    src/MetricCard.cpp
    src/CsvLogger.h
    src/CsvLogger.cpp
    src/SimulationGenerator.h
    src/SimulationGenerator.cpp
    src/Theme.h
)

target_link_libraries(ReservorioInteligente PRIVATE Qt6::Widgets Qt6::SerialPort)

if (UNIX AND NOT APPLE)
    target_compile_options(ReservorioInteligente PRIVATE -Wall -Wextra -Wpedantic)
endif()
