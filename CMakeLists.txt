cmake_minimum_required(VERSION 3.21)
project(UmbrathelLauncher VERSION 0.1.0 LANGUAGES CXX)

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

qt_add_executable(UmbrathelLauncher
  ${APP_SOURCES}
  resources/resources.qrc
)

target_include_directories(UmbrathelLauncher PRIVATE ${CMAKE_SOURCE_DIR}/src)

if(WIN32)
  target_sources(UmbrathelLauncher PRIVATE packaging/windows/app.rc)
endif()

if(APPLE)
  set(ICNS_FILE ${CMAKE_SOURCE_DIR}/packaging/macos/app-icon.icns)
  target_sources(UmbrathelLauncher PRIVATE ${ICNS_FILE})
  set_source_files_properties(${ICNS_FILE} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
endif()

target_link_libraries(UmbrathelLauncher PRIVATE
  Qt6::Widgets
  Qt6::Network
  Qt6::Concurrent
)

target_compile_definitions(UmbrathelLauncher PRIVATE
  APP_VERSION="${PROJECT_VERSION}"
  APP_NAME="Umbrathel Launcher"
  GITHUB_OWNER_REPO="carontumrotumero/Umbrathel-launcher"
)

set_target_properties(UmbrathelLauncher PROPERTIES
  WIN32_EXECUTABLE ON
)

if(APPLE)
  set_target_properties(UmbrathelLauncher PROPERTIES
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_BUNDLE_NAME "Umbrathel Launcher"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.umbrathel.launcher"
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
  set(CPACK_PACKAGE_INSTALL_DIRECTORY "UmbrathelLauncher")
elseif(APPLE)
  set(CPACK_GENERATOR "DragNDrop")
elseif(UNIX)
  set(CPACK_GENERATOR "DEB;TGZ")
  set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Umbrathel")
  set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6widgets6, libqt6network6, default-jre | openjdk-17-jre")
  set(CPACK_DEBIAN_PACKAGE_SECTION "games")
endif()

set(CPACK_PACKAGE_NAME "UmbrathelLauncher")
set(CPACK_PACKAGE_VENDOR "Umbrathel")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_EXECUTABLES "UmbrathelLauncher" "Umbrathel Launcher")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")

install(TARGETS UmbrathelLauncher
  RUNTIME DESTINATION bin
  BUNDLE DESTINATION .
)

if(UNIX AND NOT APPLE)
  install(FILES ${CMAKE_SOURCE_DIR}/packaging/linux/umbrathel-launcher.desktop
    DESTINATION share/applications)
  install(FILES ${CMAKE_SOURCE_DIR}/resources/icons/app-icon.png
    DESTINATION share/icons/hicolor/256x256/apps
    RENAME umbrathel-launcher.png)
endif()

include(CPack)
