cmake_minimum_required(VERSION 3.21)

project(QuillLinux LANGUAGES C CXX)

# Testes são registrados na raiz do build, para o ctest encontrá-los.
enable_testing()

# Dependências de terceiros (Scintilla, Lexilla) e o aplicativo.
add_subdirectory(third_party)
add_subdirectory(app)

# SDK de plugins.
add_subdirectory(sdk)

# Plugins que acompanham o Quill.
add_subdirectory(plugins)

# Pacotes: .tar.gz (instalação universal) e .deb. Gere com `cpack` na pasta de build.
set(CPACK_PACKAGE_NAME "quill")
set(CPACK_PACKAGE_VERSION "0.1.3")
set(CPACK_PACKAGE_VENDOR "smacena")
set(CPACK_PACKAGE_CONTACT "smacena <18728827+smacena@users.noreply.github.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Quill: editor de texto e código com o comportamento do Notepad++")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")
set(CPACK_GENERATOR "TGZ;DEB")
set(CPACK_DEBIAN_PACKAGE_SECTION "editors")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-qpa-plugins")  # o plugin de plataforma (xcb, wayland, offscreen) do Qt; sem ele a janela não abre
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "hunspell, curl, openssh-client, qt6-wayland")  # ortografia, FTP/SFTP e Wayland nativo
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# Desinstalação: `cmake --build <pasta-de-build> --target uninstall` remove o que a última instalação copiou.
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/cmake/cmake_uninstall.cmake.in
               ${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake IMMEDIATE @ONLY)
add_custom_target(uninstall COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake)

include(CPack)
