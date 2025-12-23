cmake_minimum_required(VERSION 3.16)
project(SignalAnalyzer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# 查找Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network SerialPort)

# 直接使用相对路径，不分子目录
set(SOURCES
    main.cpp
    mainwindow.cpp
    waveformdrawer.cpp
    udpanalyzer.cpp
    serialanalyzer.cpp
)

set(HEADERS
    mainwindow.h
    waveformdrawer.h
    udpanalyzer.h
    serialanalyzer.h
)

set(FORMS
    mainwindow.ui
    # 只包含这一个UI文件
)

add_executable(SignalAnalyzer ${SOURCES} ${HEADERS} ${FORMS})

target_link_libraries(SignalAnalyzer
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
    Qt6::SerialPort
)

if(WIN32)
    target_link_libraries(SignalAnalyzer setupapi)
endif()
