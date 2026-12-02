# Nucleo portavel: sem janela, sem D-Bus, sem PipeWire. Tudo aqui roda em teste automatizado.
add_library(tse_core STATIC
    Geometry.cpp
    RegionSpec.cpp
    PresetStore.cpp
    PixelBuffer.cpp
    TimerReader.cpp
    PlasmaTimer.cpp
    SpriteTemplate.cpp
    PlasmaMonitor.cpp
    SpellCooldownMonitor.cpp
    AlertStorage.cpp
    TibiaTitle.cpp
    EditorModel.cpp
    ObsPublisher.cpp
    ObsScriptRegistration.cpp)
target_include_directories(tse_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(tse_core PUBLIC Qt6::Core Qt6::Gui)
target_compile_options(tse_core PRIVATE -Wall -Wextra)

# Os sprites sao os mesmos do app Windows (nao duplicados no repositorio).
set(TSE_ASSETS ${CMAKE_CURRENT_SOURCE_DIR}/../../../src/TibiaScarabEye/Assets)
qt_add_resources(tse_core sprites PREFIX "/Sprites" BASE ${TSE_ASSETS}/Sprites
    FILES ${TSE_ASSETS}/Sprites/Collar_of_Red_Plasma.gif ${TSE_ASSETS}/Sprites/Ring_of_Red_Plasma.gif ${TSE_ASSETS}/Sprites/Executioners_Throw.gif)
