cmake_minimum_required(VERSION 3.21)

project(QuillLinux LANGUAGES CXX)

# Testes são registrados na raiz do build, para o ctest encontrá-los.
enable_testing()

# Por enquanto, o repositório contém só o SDK de plugins.
add_subdirectory(sdk)
