# Plugin de exemplo do Quill para Linux.
# Gera hello.so. Funciona dentro do repositório e no pacote do SDK.
add_library(hello MODULE HelloPlugin.cpp)
target_include_directories(hello PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../include)
target_compile_features(hello PRIVATE cxx_std_17)
set_target_properties(hello PROPERTIES PREFIX "" OUTPUT_NAME "hello")
