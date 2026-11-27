# Aplicativo Quill para Linux. Por enquanto: uma janela com o editor.
find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets PrintSupport Network)
find_package(Boost 1.74 REQUIRED COMPONENTS regex)
find_package(PkgConfig REQUIRED)
pkg_check_modules(UCHARDET REQUIRED IMPORTED_TARGET uchardet)
pkg_check_modules(PUGIXML REQUIRED IMPORTED_TARGET pugixml)

set(CMAKE_AUTOMOC ON)

add_executable(quill
  src/main.cpp
  src/MainWindow.cpp
  src/MainWindow.h
  src/FileIO.cpp
  src/FileIO.h
  src/EditOps.cpp
  src/EditOps.h
  src/FindOps.cpp
  src/Encodings.cpp
  src/MainWindowExtras.cpp
  src/MainWindowTools.cpp
  src/PluginHost.cpp
  src/PluginManager.cpp
  src/PluginManager.h
  src/Encodings.h
  src/Languages.cpp
  src/Languages.h
  src/FindOps.h
  src/FindDialog.cpp
  src/FindDialog.h
  src/SelfTest.cpp
  src/SelfTest.h
  src/Themes.cpp
  src/Themes.h
  src/Translations.cpp
  src/Translations.h
  src/Udl.cpp
  src/Udl.h
  src/Apis.cpp
  src/Apis.h
  src/PluginsAdmin.cpp
  src/PluginsAdmin.h
  src/StyleConfigurator.cpp
  src/StyleConfigurator.h
  src/FindInFiles.cpp
  src/FindInFiles.h
  src/SingleInstance.cpp
  src/SingleInstance.h
  src/LangKeywords.cpp
  src/LangKeywords.h
  src/ExternalLexers.cpp
  src/ExternalLexers.h
  src/Preferences.cpp
  src/Preferences.h
  src/Printing.cpp
  src/FunctionList.cpp
  src/FunctionList.h
  src/Views.cpp
  src/WindowsDialog.cpp
  src/Macros.cpp
  src/RunCommands.cpp
  src/UdlDialog.cpp
  src/NppMenu.cpp
  src/MainWindowFind.cpp
  src/Accessibility.cpp
  src/ProjectPanel.cpp)
# Pasta dos temas do código-fonte (em desenvolvimento e nos testes); a instalada fica em share/quill/themes.
target_compile_definitions(quill PRIVATE QUILL_THEMES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/themes"
  QUILL_APIS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/apis"
  QUILL_LANGS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/langs"
  QUILL_FUNCLIST_DIR="${CMAKE_CURRENT_SOURCE_DIR}/functionList"
  QUILL_NATIVELANG_DIR="${CMAKE_CURRENT_SOURCE_DIR}/nativeLang"
  QUILL_UDL_DIR="${CMAKE_CURRENT_SOURCE_DIR}/udl"
  QUILL_ICONS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/icons"
  QUILL_TESTDATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests")
# Commit do código-fonte, para a verificação de versão (Ajuda > Verificar atualizações).
execute_process(COMMAND git rev-parse HEAD WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
                OUTPUT_VARIABLE QUILL_GIT_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
target_compile_definitions(quill PRIVATE QUILL_GIT_COMMIT="${QUILL_GIT_COMMIT}")
target_compile_features(quill PRIVATE cxx_std_17)
# O host exporta quill_host_send_message para os plugins; o SDK fica em sdk/include.
set_target_properties(quill PROPERTIES ENABLE_EXPORTS ON)
target_include_directories(quill PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../sdk/include)
target_link_libraries(quill PRIVATE
  scintilla_qt
  lexilla
  Qt6::Widgets
  Qt6::PrintSupport
  Qt6::Network
  ${CMAKE_DL_LIBS}
  Boost::regex
  PkgConfig::UCHARDET
  PkgConfig::PUGIXML)

# Lexer externo de teste: o Lexilla inteiro como módulo `.so` (o autoteste o carrega de build/lexers-out).
add_library(testlexer MODULE tests/TestLexerModule.cpp)
target_link_libraries(testlexer PRIVATE -Wl,--whole-archive lexilla -Wl,--no-whole-archive)
set_target_properties(testlexer PROPERTIES PREFIX "" LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lexers-out)
add_dependencies(quill testlexer)

# Teste de fumaça: abre a janela sem tela e fecha.
enable_testing()
add_test(NAME quill_smoke COMMAND quill --smoke)
set_tests_properties(quill_smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Autoteste do aplicativo: abas, abrir, salvar, codificações e fim de linha.
add_test(NAME quill_selftest COMMAND quill --selftest)
set_tests_properties(quill_selftest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QUILL_HEADLESS=1")

# Instalação: o programa (comando quill), o atalho .desktop e o ícone nos tamanhos padrão.
install(TARGETS quill RUNTIME DESTINATION bin)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/themes/ DESTINATION share/quill/themes FILES_MATCHING PATTERN "*.xml")
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/langs/langs.model.xml DESTINATION share/quill)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/icons/ DESTINATION share/quill/icons FILES_MATCHING PATTERN "*.png")
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/udl/ DESTINATION share/quill/udl FILES_MATCHING PATTERN "*.xml")
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/nativeLang/ DESTINATION share/quill/nativeLang FILES_MATCHING PATTERN "*.xml")
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/functionList/ DESTINATION share/quill/functionList FILES_MATCHING PATTERN "*.xml")
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/apis/ DESTINATION share/quill/autoComplete FILES_MATCHING PATTERN "*.xml")
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/../packaging/quill.desktop DESTINATION share/applications)
foreach(size 16 32 128 256 512)
  install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/../packaging/icons/hicolor/${size}x${size}/apps/quill.png
          DESTINATION share/icons/hicolor/${size}x${size}/apps)
endforeach()
