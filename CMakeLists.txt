cmake_minimum_required(VERSION 3.21)

project(QuillLinux LANGUAGES C CXX)

# Testes são registrados na raiz do build, para o ctest encontrá-los.
enable_testing()

# Dependências de terceiros (Scintilla, Lexilla) e o aplicativo.
add_subdirectory(third_party)
add_subdirectory(app)

# SDK de plugins.
add_subdirectory(sdk)
