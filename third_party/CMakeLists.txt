# Scintilla (backend Qt) e Lexilla, da versão de referência do Notepad++.
find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Core5Compat)

set(CMAKE_AUTOMOC ON)

# Núcleo do Scintilla (portátil).
file(GLOB SCINTILLA_CORE CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/scintilla/src/*.cxx)
add_library(scintilla STATIC ${SCINTILLA_CORE})
target_include_directories(scintilla PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/scintilla/include
  ${CMAKE_CURRENT_SOURCE_DIR}/scintilla/src)
target_compile_features(scintilla PRIVATE cxx_std_17)
# Expressões regulares do Notepad++: Boost.Regex no lugar do motor embutido do Scintilla.
find_package(Boost 1.74 REQUIRED COMPONENTS regex)
target_compile_definitions(scintilla PUBLIC SCI_OWNREGEX)
target_link_libraries(scintilla PUBLIC Boost::regex)

# Widget Qt do Scintilla.
add_library(scintilla_qt STATIC
  scintilla/qt/ScintillaEditBase/ScintillaEditBase.cpp
  scintilla/qt/ScintillaEditBase/PlatQt.cpp
  scintilla/qt/ScintillaEditBase/ScintillaQt.cpp
)
target_include_directories(scintilla_qt PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/scintilla/qt/ScintillaEditBase
  ${CMAKE_CURRENT_SOURCE_DIR}/scintilla/qt)
target_link_libraries(scintilla_qt PUBLIC scintilla Qt6::Widgets Qt6::Core5Compat)
target_compile_features(scintilla_qt PRIVATE cxx_std_17)

# Lexilla: lexers de realce de sintaxe.
file(GLOB LEXILLA_LEXLIB CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/lexilla/lexlib/*.cxx)
file(GLOB LEXILLA_LEXERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/lexilla/lexers/*.cxx)
add_library(lexilla STATIC
  lexilla/src/Lexilla.cxx
  ${LEXILLA_LEXLIB}
  ${LEXILLA_LEXERS})
target_include_directories(lexilla PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/lexilla/include
  ${CMAKE_CURRENT_SOURCE_DIR}/lexilla/lexlib)
target_compile_definitions(lexilla PUBLIC LEXILLA_STATIC)
set_target_properties(lexilla PROPERTIES POSITION_INDEPENDENT_CODE ON)  # também vira módulo de teste de lexer externo
# Lexilla usa ILexer.h, do Scintilla.
target_include_directories(lexilla PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/scintilla/include)
target_compile_features(lexilla PRIVATE cxx_std_17)
