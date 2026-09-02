cmake_minimum_required(VERSION 3.21)
project(Voxelix VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Concurrent)
qt_standard_project_setup()

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_SOURCE_DIR}/src/*.cpp
  ${CMAKE_SOURCE_DIR}/src/*.h
)

qt_add_executable(Voxelix
  ${APP_SOURCES}
  resources/resources.qrc
)

target_include_directories(Voxelix PRIVATE ${CMAKE_SOURCE_DIR}/src)

if(WIN32)
  target_sources(Voxelix PRIVATE packaging/windows/app.rc)
endif()

if(APPLE)
  set(ICNS_FILE ${CMAKE_SOURCE_DIR}/packaging/macos/app-icon.icns)
  target_sources(Voxelix PRIVATE ${ICNS_FILE})
  set_source_files_properties(${ICNS_FILE} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
endif()

target_link_libraries(Voxelix PRIVATE
  Qt6::Widgets
  Qt6::Network
  Qt6::Concurrent
)

# Client ID publico (no-secreto) de una app registrada en Azure AD para el login con
# Microsoft. Se registra UNA sola vez por quien compila/distribuye el launcher (no por
# cada usuario final) — ver README, seccion "Login con Microsoft". Un client_id de app
# "publica" (sin secret) no es informacion sensible, por eso va compilado en el binario.
#
# Default temporal: el client ID publico de Prism Launcher, compartido explicitamente
# por su propio proyecto para que forks/builds de terceros lo usen mientras no tengan
# el suyo ("By using this key in your builds you accept the terms of use laid down in
# https://learn.microsoft.com/en-us/legal/microsoft-identity-platform/terms-of-use" —
# ver CMakeLists.txt de github.com/PrismLauncher/PrismLauncher). Recomendado: reemplazar
# por un client ID propio de Voxelix cuando sea viable registrar uno (ver README).
set(VOXELIX_MS_CLIENT_ID "c36a9fb6-4f2a-41ff-90bd-ae7cc92031eb" CACHE STRING
    "Microsoft Azure AD public client ID para login")

target_compile_definitions(Voxelix PRIVATE
  APP_VERSION="${PROJECT_VERSION}"
  APP_NAME="Voxelix"
  GITHUB_OWNER_REPO="carontumrotumero/Voxelix"
  DEFAULT_MS_CLIENT_ID="${VOXELIX_MS_CLIENT_ID}"
)

set_target_properties(Voxelix PROPERTIES
  WIN32_EXECUTABLE ON
)

if(APPLE)
  set_target_properties(Voxelix PROPERTIES
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_BUNDLE_NAME "Voxelix"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.voxelix.launcher"
    MACOSX_BUNDLE_ICON_FILE "app-icon.icns"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
  )
endif()

if(WIN32)
  set(CPACK_GENERATOR "NSIS;ZIP")
  set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
  set(CPACK_NSIS_MODIFY_PATH OFF)
  set(CPACK_NSIS_INSTALL_ROOT "$LOCALAPPDATA\\\\Programs")
  set(CPACK_NSIS_EXECUTABLES_DIRECTORY ".")
  set(CPACK_PACKAGE_INSTALL_DIRECTORY "Voxelix")
elseif(APPLE)
  set(CPACK_GENERATOR "DragNDrop")
elseif(UNIX)
  set(CPACK_GENERATOR "DEB;TGZ")
  set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Voxelix")
  set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6widgets6, libqt6network6, default-jre | openjdk-17-jre")
  set(CPACK_DEBIAN_PACKAGE_SECTION "games")
endif()

set(CPACK_PACKAGE_NAME "Voxelix")
set(CPACK_PACKAGE_VENDOR "Voxelix")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_EXECUTABLES "Voxelix" "Voxelix")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")

install(TARGETS Voxelix
  RUNTIME DESTINATION bin
  BUNDLE DESTINATION .
)

if(UNIX AND NOT APPLE)
  install(FILES ${CMAKE_SOURCE_DIR}/packaging/linux/voxelix.desktop
    DESTINATION share/applications)
  install(FILES ${CMAKE_SOURCE_DIR}/resources/icons/app-icon.png
    DESTINATION share/icons/hicolor/256x256/apps
    RENAME voxelix.png)
endif()

include(CPack)
