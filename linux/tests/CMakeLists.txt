function(tse_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE tse_core Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

tse_test(tst_geometry)
tse_test(tst_regionspec)
tse_test(tst_presetstore)
tse_test(tst_timerreader)
target_compile_definitions(tst_timerreader PRIVATE TSE_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")
tse_test(tst_sprite)
tse_test(tst_plasmatimer)
tse_test(tst_plasmamonitor)
tse_test(tst_spellcooldown)
target_compile_definitions(tst_spellcooldown PRIVATE TSE_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")
tse_test(tst_alertstorage)
tse_test(tst_tibiatitle)
tse_test(tst_editormodel)

# Testes de interface: a previa do editor com eventos reais (QT_QPA_PLATFORM=offscreen).
find_package(Qt6 REQUIRED COMPONENTS Widgets)
add_executable(tst_editorcanvas tst_editorcanvas.cpp ${CMAKE_SOURCE_DIR}/src/ui/EditorCanvas.cpp ${CMAKE_SOURCE_DIR}/src/ui/EditorCanvas.h)
target_include_directories(tst_editorcanvas PRIVATE ${CMAKE_SOURCE_DIR}/src/ui)
target_link_libraries(tst_editorcanvas PRIVATE tse_core Qt6::Widgets Qt6::Test)
add_test(NAME tst_editorcanvas COMMAND tst_editorcanvas)
set_tests_properties(tst_editorcanvas PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Os controles de pedra e a janela sem moldura, conferidos por pixels.
add_executable(tst_stonewidgets tst_stonewidgets.cpp ${CMAKE_SOURCE_DIR}/src/ui/StoneWidgets.cpp ${CMAKE_SOURCE_DIR}/src/ui/StoneWidgets.h
    ${CMAKE_SOURCE_DIR}/src/ui/FramelessWindow.cpp ${CMAKE_SOURCE_DIR}/src/ui/FramelessWindow.h ${CMAKE_SOURCE_DIR}/src/ui/Theme.cpp)
target_include_directories(tst_stonewidgets PRIVATE ${CMAKE_SOURCE_DIR}/src/ui)
target_link_libraries(tst_stonewidgets PRIVATE tse_core Qt6::Widgets Qt6::Test)
add_test(NAME tst_stonewidgets COMMAND tst_stonewidgets)
set_tests_properties(tst_stonewidgets PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# A janela inteira do editor (foco, teclado e salvamento), com eventos reais.
add_executable(tst_areaeditor tst_areaeditor.cpp ${CMAKE_SOURCE_DIR}/src/ui/AreaEditorWindow.cpp ${CMAKE_SOURCE_DIR}/src/ui/AreaEditorWindow.h
    ${CMAKE_SOURCE_DIR}/src/ui/EditorCanvas.cpp ${CMAKE_SOURCE_DIR}/src/ui/EditorCanvas.h ${CMAKE_SOURCE_DIR}/src/ui/LayerList.cpp ${CMAKE_SOURCE_DIR}/src/ui/LayerList.h
    ${CMAKE_SOURCE_DIR}/src/ui/StoneWidgets.cpp ${CMAKE_SOURCE_DIR}/src/ui/StoneWidgets.h ${CMAKE_SOURCE_DIR}/src/ui/Theme.cpp ${CMAKE_SOURCE_DIR}/src/platform/WindowTracker.h)
target_include_directories(tst_areaeditor PRIVATE ${CMAKE_SOURCE_DIR}/src/ui ${CMAKE_SOURCE_DIR}/src/platform)
target_link_libraries(tst_areaeditor PRIVATE tse_core Qt6::Widgets Qt6::Test)
add_test(NAME tst_areaeditor COMMAND tst_areaeditor)
set_tests_properties(tst_areaeditor PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
tse_test(tst_obspublisher)
tse_test(tst_obsscript)

# A opacidade da overlay, conferida por pixels sobre um fundo conhecido.
find_package(LayerShellQt REQUIRED)
add_executable(tst_overlay tst_overlay.cpp ${CMAKE_SOURCE_DIR}/src/ui/Overlay.cpp ${CMAKE_SOURCE_DIR}/src/ui/Overlay.h ${CMAKE_SOURCE_DIR}/src/ui/Theme.cpp)
target_include_directories(tst_overlay PRIVATE ${CMAKE_SOURCE_DIR}/src/ui)
target_link_libraries(tst_overlay PRIVATE tse_core Qt6::Widgets Qt6::Test LayerShellQt::Interface)
add_test(NAME tst_overlay COMMAND tst_overlay)
set_tests_properties(tst_overlay PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
