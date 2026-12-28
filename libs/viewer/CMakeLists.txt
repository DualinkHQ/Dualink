cmake_minimum_required(VERSION 3.24)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    project(DualinkViewer LANGUAGES CXX)
    include(CTest)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Core)
    qt_standard_project_setup(REQUIRES 6.8)
    set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Qml Quick QuickControls2 Network Multimedia Concurrent Svg)
file(GLOB symbols RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS "lucide/*.svg")
set_source_files_properties(Motion.qml I18n.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(dualink_viewer
    STATIC
    URI Dualink.Viewer
    DEPENDENCIES QtQuick
    QML_FILES I18n.qml KeySurface.qml LevelSlider.qml Sky.qml Sheet.qml ViewerPage.qml ViewerStage.qml ViewerSurface.qml ViewerOptions.qml VButton.qml DeviceView.qml
              ConsoleAddress.qml ViewerStart.qml ViewerExit.qml
              PathPicker.qml FinishPicker.qml DropSelect.qml RoundedField.qml Motion.qml Reveal.qml Dismiss.qml
    RESOURCES air.svg clouds.svg sky.png ${symbols}
    SOURCES glyph.h viewer.h viewer.cpp network.cpp network.h packets.cpp packets.h
            shellitem.h shellitem.cpp console.cpp console.hpp
            decoder.cpp decoder.h audio.cpp audio.h recording.cpp recording.h
            gamepad.cpp gamepad.h demo.cpp demo.h
)
target_compile_features(dualink_viewer PUBLIC cxx_std_20)
target_include_directories(dualink_viewer PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dualink_viewer PUBLIC Qt6::Svg Qt6::Quick Qt6::Network Qt6::Multimedia PRIVATE Qt6::QuickControls2 Qt6::Concurrent)
if(MSVC)
    target_compile_options(dualink_viewer PRIVATE /utf-8 /W4)
    target_compile_definitions(dualink_viewer PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()
if(WIN32)
    target_link_libraries(dualink_viewer PRIVATE Xinput9_1_0)
elseif(APPLE)
    enable_language(OBJCXX)
    set_source_files_properties(gamepad.cpp PROPERTIES LANGUAGE OBJCXX)
    set_property(TARGET dualink_viewer PROPERTY OBJCXX_STANDARD 20)
    target_link_libraries(dualink_viewer PRIVATE "-framework GameController" "-framework Foundation")
endif()

if(NOT DEFINED BUILD_TESTING OR BUILD_TESTING)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Test)
    qt_add_executable(viewer_tests tests.cpp)
    set_target_properties(viewer_tests PROPERTIES WIN32_EXECUTABLE OFF MACOSX_BUNDLE OFF)
    target_link_libraries(viewer_tests PRIVATE Qt6::Test dualink_viewer dualink_viewerplugin)
    add_test(NAME viewer COMMAND viewer_tests)
    set_tests_properties(viewer PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()
