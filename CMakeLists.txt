cmake_minimum_required(VERSION 3.21)
project(QuickMuse VERSION 0.1.0 LANGUAGES CXX)

set(MUSE_BACKEND_DIR "" CACHE PATH "muse-backend checkout with a built dist/muse-backend")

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

if(NOT MUSE_BACKEND_DIR STREQUAL "")
    set(backend_executable "${MUSE_BACKEND_DIR}/dist/muse-backend")
    set(backend_license "${MUSE_BACKEND_DIR}/LICENSE")
    execute_process(COMMAND test -f "${backend_executable}" -a -x "${backend_executable}"
        RESULT_VARIABLE backend_executable_check)
    if(NOT backend_executable_check STREQUAL "0")
        message(FATAL_ERROR "MUSE_BACKEND_DIR must contain an executable at ${backend_executable}")
    endif()
    if(NOT EXISTS "${backend_license}" OR IS_DIRECTORY "${backend_license}")
        message(FATAL_ERROR "MUSE_BACKEND_DIR must contain the backend license at ${backend_license}")
    endif()

    set(backend_runtime_dir quickmuse-runtime)
    set(backend_build_dir "$<TARGET_FILE_DIR:quickmuse>/${backend_runtime_dir}")
    target_compile_definitions(quickmuse PRIVATE QUICKMUSE_BACKEND_PATH="${backend_runtime_dir}/muse-backend")
    add_custom_target(quickmuse_runtime
        COMMAND ${CMAKE_COMMAND} -E make_directory "${backend_build_dir}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${backend_executable}" "${backend_license}" "${backend_build_dir}"
        VERBATIM
    )
    add_dependencies(quickmuse quickmuse_runtime)

    install(PROGRAMS "${backend_build_dir}/muse-backend" DESTINATION "${CMAKE_INSTALL_BINDIR}/${backend_runtime_dir}")
    install(FILES "${backend_build_dir}/LICENSE" DESTINATION "${CMAKE_INSTALL_BINDIR}/${backend_runtime_dir}")
endif()
