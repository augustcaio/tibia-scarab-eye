find_package(Qt6 REQUIRED COMPONENTS Widgets DBus Multimedia)
find_package(KF6GlobalAccel REQUIRED)
find_package(LayerShellQt REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET libpipewire-0.3)

qt_add_resources(TSE_RESOURCES ${CMAKE_SOURCE_DIR}/resources/resources.qrc)
set(PLATFORM ${CMAKE_SOURCE_DIR}/src/platform)
set(UI ${CMAKE_SOURCE_DIR}/src/ui)

add_executable(tibia-scarab-eye
    main.cpp MainWindow.cpp AlertController.cpp
    ${PLATFORM}/WindowTracker.h ${PLATFORM}/KWinWindowTracker.cpp ${PLATFORM}/FrameCapture.cpp ${PLATFORM}/Hotkeys.cpp
    ${PLATFORM}/FileAlertSound.cpp ${PLATFORM}/Paths.cpp
    ${UI}/Theme.cpp ${UI}/StoneWidgets.cpp ${UI}/FramelessWindow.cpp ${UI}/PromptDialog.cpp ${UI}/Overlay.cpp ${UI}/EditorCanvas.cpp ${UI}/LayerList.cpp ${UI}/AreaEditorWindow.cpp
    ${TSE_RESOURCES})
target_include_directories(tibia-scarab-eye PRIVATE . ${PLATFORM} ${UI})
# So nos builds de desenvolvimento: o pacote (Release) nao carrega o caminho do repositorio.
if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_definitions(tibia-scarab-eye PRIVATE TSE_DEV_SOUNDS_DIR="${CMAKE_SOURCE_DIR}/../src/TibiaScarabEye/Assets/Sounds"
                               TSE_DEV_OBS_SCRIPT="${CMAKE_SOURCE_DIR}/obs/TibiaScarabEye.lua")
endif()
target_compile_options(tibia-scarab-eye PRIVATE -Wall -Wextra -Wno-missing-field-initializers)
target_link_libraries(tibia-scarab-eye PRIVATE tse_core Qt6::Widgets Qt6::DBus Qt6::Multimedia KF6::GlobalAccel LayerShellQt::Interface PkgConfig::PIPEWIRE)

# Instalacao (prefixo /usr no pacote): executavel, entrada de menu, icones e os sons dos alertas (Paths::soundFolders procura
# em ../share/tibia-scarab-eye/sounds a partir do executavel).
include(GNUInstallDirs)
install(TARGETS tibia-scarab-eye RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_SOURCE_DIR}/packaging/tibia-scarab-eye.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
foreach(size 16 32 48 64 128 256)
    install(FILES ${CMAKE_SOURCE_DIR}/packaging/icons/${size}.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps RENAME tibia-scarab-eye.png)
endforeach()
install(FILES ${CMAKE_SOURCE_DIR}/packaging/icons/tibia-scarab-eye.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES ${CMAKE_SOURCE_DIR}/obs/TibiaScarabEye.lua DESTINATION ${CMAKE_INSTALL_DATADIR}/tibia-scarab-eye/obs)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/../src/TibiaScarabEye/Assets/Sounds/ DESTINATION ${CMAKE_INSTALL_DATADIR}/tibia-scarab-eye/sounds)
