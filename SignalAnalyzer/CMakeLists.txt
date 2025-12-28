cmake_minimum_required(VERSION 3.16)
project(SignalAnalyzer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

#强制使用QT6.9.3而不是6.9.2（自动搜索常常会搜索到这里）
#set(CMAKE_PREFIX_PATH "D:/SoftWare/QT/6.9.3/mingw_64/lib/cmake")

set(Qt6_DIR "D:/SoftWare/QT/6.9.3/mingw_64/lib/cmake/Qt6")
# 查找Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network SerialPort Sql)


# 直接使用相对路径，不分子目录
set(SOURCES
    main.cpp
    mainwindow.cpp
    waveformdrawer.cpp
    udpanalyzer.cpp
    serialanalyzer.cpp
    dbmanager.cpp
    waveformmanager.cpp
    databaseviewer.cpp
    waveformpreviewtooltip.cpp
)

set(HEADERS
    mainwindow.h
    waveformdrawer.h
    udpanalyzer.h
    serialanalyzer.h
    dbmanager.h
    waveformmanager.h
    databaseviewer.h
    waveformpreviewtooltip.h
)

set(FORMS
    mainwindow.ui
    # 只包含这一个UI文件
)

add_executable(SignalAnalyzer ${SOURCES} ${HEADERS} ${FORMS}
    databaseviewer.h
    databaseviewer.cpp
    waveformpreviewtooltip.cpp
    waveformpreviewtooltip.h



)

target_link_libraries(SignalAnalyzer
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
    Qt6::SerialPort
    Qt6::Sql
)

if(WIN32)
    target_link_libraries(SignalAnalyzer setupapi)
  #  set(MARIADB_DIR "C:/Program Files/MariaDB 12.1")
  #  # 包含目录
  #  include_directories(${MARIADB_DIR}/include)
  #  # 链接库
  #  target_link_libraries(SignalAnalyzer
  #      ${MARIADB_DIR}/lib/libmariadb.lib)
  #      # 或 ${MARIADB_DIR}/lib/libmysql.lib

endif()
