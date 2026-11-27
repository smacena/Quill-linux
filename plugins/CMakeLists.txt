find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)
find_package(PkgConfig REQUIRED)

# Plugins que acompanham o Quill (.so). Cada pasta gera um plugin; instalados em share/quill/plugins.
set(QUILL_BUNDLED_PLUGINS "")
function(quill_plugin name)
  cmake_parse_arguments(P "" "" "SOURCES;LIBS;INCLUDES" ${ARGN})
  add_library(${name} MODULE ${P_SOURCES})
  target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../sdk/include ${CMAKE_CURRENT_SOURCE_DIR} ${P_INCLUDES})
  target_compile_features(${name} PRIVATE cxx_std_17)
  set_target_properties(${name} PROPERTIES PREFIX "" OUTPUT_NAME "${name}"
                        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins-out)
  if(P_LIBS)
    target_link_libraries(${name} PRIVATE ${P_LIBS})
  endif()
  install(TARGETS ${name} LIBRARY DESTINATION share/quill/plugins)
endfunction()

quill_plugin(mimetools SOURCES mimetools/MimeToolsPlugin.cpp mimetools/b64.cpp mimetools/qp.cpp
             mimetools/url.cpp mimetools/saml.cpp mimetools/tinflate.c)
quill_plugin(converter SOURCES converter/ConverterPlugin.cpp LIBS Qt6::Widgets)
quill_plugin(nppexport SOURCES nppexport/NppExportPlugin.cpp LIBS Qt6::Widgets)
quill_plugin(jsonviewer SOURCES jsonviewer/JsonViewerPlugin.cpp LIBS Qt6::Widgets)
pkg_check_modules(PUGIXML_PLUGIN REQUIRED IMPORTED_TARGET pugixml)
quill_plugin(xmltools SOURCES xmltools/XmlToolsPlugin.cpp LIBS Qt6::Widgets PkgConfig::PUGIXML_PLUGIN)
quill_plugin(hexeditor SOURCES hexeditor/HexEditorPlugin.cpp LIBS Qt6::Widgets)
quill_plugin(compare SOURCES compare/ComparePlugin.cpp LIBS Qt6::Widgets)
