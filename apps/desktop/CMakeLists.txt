qt_add_executable(Dualink WIN32 MACOSX_BUNDLE main.cpp)
if(WIN32)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)
    target_link_libraries(Dualink PRIVATE Qt6::Widgets)
    target_sources(Dualink PRIVATE icon.rc)
    set_property(SOURCE icon.rc APPEND PROPERTY OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/dualink.ico")
endif()
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
file(GLOB icons RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS "icons/*.svg")
qt_add_qml_module(Dualink
    URI Dualink.Desktop
    SOURCES hub.h hub.cpp devices.cpp desktopservice.h desktopservice.cpp
    QML_FILES Main.qml WindowBar.qml Theme.qml MenuDock.qml MenuStrip.qml CmdButton.qml PageBody.qml Pairing.qml NetworkSetup.qml Devices.qml
              PageTitle.qml Option.qml Section.qml Connection.qml Remote.qml Controls.qml Panel.qml Files.qml SettingsPage.qml DeviceSettings.qml FirstRun.qml
    RESOURCES dualink.svg dualink.png dualink.ico ui-cjk.otf ${icons}
    IMPORTS Dualink.Viewer)
target_compile_features(Dualink PRIVATE cxx_std_20)
target_include_directories(Dualink PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(Dualink PRIVATE dualink_session dualink_viewer dualink_viewerplugin Qt6::Quick Qt6::QuickControls2)
set_target_properties(Dualink PROPERTIES MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.dualinkhq.Dualink"
    MACOSX_BUNDLE_BUNDLE_NAME "Dualink" MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in")
install(TARGETS Dualink RUNTIME DESTINATION bin BUNDLE DESTINATION .)
if(APPLE OR WIN32)
    if(WIN32)
        set(deployment DEPLOY_TOOL_OPTIONS --no-opengl-sw --no-system-d3d-compiler --no-system-dxc-compiler --no-translations)
    endif()
    qt_generate_deploy_qml_app_script(TARGET Dualink OUTPUT_SCRIPT app_deploy NO_UNSUPPORTED_PLATFORM_ERROR ${deployment})
    install(SCRIPT ${app_deploy})
endif()
