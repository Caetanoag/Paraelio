cmake_minimum_required(VERSION 3.21)
project(QuickMuse VERSION 0.1.0 LANGUAGES CXX)

find_package(Qt6 6.7 REQUIRED COMPONENTS Quick QuickControls2 Network)
qt_standard_project_setup(REQUIRES 6.7)
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.8)
    qt_policy(SET QTP0004 NEW)
endif()

qt_add_executable(quickmuse
    src/main.cpp
    src/SocketClient.cpp
    src/SocketClient.h
    src/Artwork.cpp
    src/Artwork.h
)
target_compile_features(quickmuse PRIVATE cxx_std_17)
target_include_directories(quickmuse PRIVATE src)
target_link_libraries(quickmuse PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network)

qt_add_qml_module(quickmuse
    URI QuickMuse
    SOURCES src/PlayerController.cpp src/PlayerController.h
    QML_FILES
        qml/Main.qml
        qml/Stage.qml
        qml/BrowserPanel.qml
        qml/QueuePanel.qml
        qml/ActionButton.qml
        qml/TrackRow.qml
        qml/Glyph.qml
    RESOURCES assets/placeholder.png
)

include(GNUInstallDirs)
install(TARGETS quickmuse RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
