# Host de teste e testes do SDK.
set(QUILL_SDK_INCLUDE ${CMAKE_CURRENT_SOURCE_DIR}/../include)

add_executable(quill_host_test host/MockHost.cpp)
target_include_directories(quill_host_test PRIVATE ${QUILL_SDK_INCLUDE})
target_compile_features(quill_host_test PRIVATE cxx_std_17)
# Exporta os símbolos do host para os plugins carregados com dlopen.
set_target_properties(quill_host_test PROPERTIES ENABLE_EXPORTS ON)
target_link_libraries(quill_host_test PRIVATE ${CMAKE_DL_LIBS})

# Plugins de teste que devem ser recusados pelo host.
add_library(plugin_no_version MODULE fixtures/plugin_stub.cpp)
target_include_directories(plugin_no_version PRIVATE ${QUILL_SDK_INCLUDE})
target_compile_definitions(plugin_no_version PRIVATE QUILL_TEST_NO_VERSION)
set_target_properties(plugin_no_version PROPERTIES PREFIX "")

add_library(plugin_bad_version MODULE fixtures/plugin_stub.cpp)
target_include_directories(plugin_bad_version PRIVATE ${QUILL_SDK_INCLUDE})
target_compile_definitions(plugin_bad_version PRIVATE QUILL_TEST_BAD_VERSION)
set_target_properties(plugin_bad_version PROPERTIES PREFIX "")

add_test(NAME utf8_helpers COMMAND quill_host_test --utf-selftest)
add_test(NAME hello_plugin_loads COMMAND quill_host_test $<TARGET_FILE:hello>)
add_test(NAME refuses_plugin_without_version
         COMMAND quill_host_test --expect-refusal $<TARGET_FILE:plugin_no_version>)
add_test(NAME refuses_plugin_wrong_version
         COMMAND quill_host_test --expect-refusal $<TARGET_FILE:plugin_bad_version>)
