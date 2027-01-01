cmake_minimum_required(VERSION 3.21)

project(copy-verifier
    VERSION 2.0.0
    DESCRIPTION "Check that a backup is complete and valid"
    LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Stable reverse-DNS identity and visible display name.
set(APP_DISPLAY_NAME "Copy Verifier")
set(APP_DESKTOP_ID "io.github.diocesishispaniarum7.CopyVerifier")
set(APP_ICON_NAME "${APP_DESKTOP_ID}")

option(COPY_VERIFIER_DEPLOY_QT
    "Generate and install the Qt QML deployment script" ON)

# I18N_TRANSLATED_LANGUAGES requires Qt 6.7 or newer.
find_package(Qt6 6.7 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    QuickDialogs2
    Concurrent
    LinguistTools)

qt_standard_project_setup(REQUIRES 6.7
    I18N_SOURCE_LANGUAGE en
    I18N_TRANSLATED_LANGUAGES es ca)

# Generate qmldir files for subdirectories containing QML components.
qt_policy(SET QTP0004 NEW)

# Business logic (no GUI dependency), reusable from unit tests.
add_library(copy-verifier_core STATIC
    src/core/appinfo.h
    src/core/comparador.h
    src/core/comparador.cpp
    src/core/resultadosmodelo.h
    src/core/resultadosmodelo.cpp
    src/core/verificador.h
    src/core/verificador.cpp)

target_include_directories(copy-verifier_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core")

target_link_libraries(copy-verifier_core PUBLIC
    Qt6::Core
    Qt6::Concurrent)

if(MSVC)
    target_compile_options(copy-verifier_core PRIVATE /W4)
else()
    target_compile_options(copy-verifier_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Application executable (UI wiring + platform implementations).
qt_add_executable(copy-verifier
    src/main.cpp
    src/ui/traduccion.h
    src/ui/traduccion.cpp
    platform/entorno.h
    platform/entorno.cpp
    platform/sistemas.h
    platform/sistemas.cpp)

target_include_directories(copy-verifier PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui"
    "${CMAKE_CURRENT_SOURCE_DIR}/platform")

target_link_libraries(copy-verifier PRIVATE
    copy-verifier_core
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2)

target_compile_definitions(copy-verifier PRIVATE
    APP_VERSION="${PROJECT_VERSION}"
    APP_DISPLAY_NAME="${APP_DISPLAY_NAME}"
    APP_DESKTOP_ID="${APP_DESKTOP_ID}"
    APP_ICON_NAME="${APP_ICON_NAME}")

if(MSVC)
    target_compile_options(copy-verifier PRIVATE /W4)
else()
    target_compile_options(copy-verifier PRIVATE -Wall -Wextra -Wpedantic)
endif()

# QML module.
qt_add_qml_module(copy-verifier
    URI CopyVerifier
    VERSION 1.0
    QML_FILES
        src/qml/Main.qml
        src/qml/components/AboutDialog.qml
        src/qml/components/AppButton.qml
        src/qml/components/FolderField.qml
        src/qml/components/LinkLabel.qml
        src/qml/components/SettingsDialog.qml
        src/qml/components/SummaryChip.qml
        src/qml/components/VerifierPanel.qml)

# Application assets (accessible via :/icons/app.svg and :/icons/app.png).
qt_add_resources(copy-verifier "app_assets"
    PREFIX "/icons"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons"
    FILES
        assets/icons/app.svg
        assets/icons/app.png)

# Source .ts files are versioned in translations/; .qm files are generated in
# build/ and embedded under :/i18n.
qt_add_translations(copy-verifier
    SOURCE_TARGETS copy-verifier copy-verifier_core
    TS_FILE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/translations"
    NO_GENERATE_PLURALS_TS_FILE)

if(WIN32)
    enable_language(RC)
    # Absolute quoted path works with MinGW even if a path contains spaces.
    set(APP_ICON_RC_PATH "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/app.ico")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/packaging/app.rc.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/copy-verifier.rc" @ONLY)
    target_sources(copy-verifier PRIVATE
                   "${CMAKE_CURRENT_BINARY_DIR}/copy-verifier.rc")
endif()

set_target_properties(copy-verifier PROPERTIES
    WIN32_EXECUTABLE $<BOOL:${WIN32}>
    MACOSX_BUNDLE_GUI_IDENTIFIER "${APP_DESKTOP_ID}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}"
    MACOSX_BUNDLE FALSE)

install(TARGETS copy-verifier
    BUNDLE DESTINATION .
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

if(UNIX AND NOT APPLE)
    install(FILES "packaging/${APP_DESKTOP_ID}.desktop"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
    install(FILES "packaging/${APP_DESKTOP_ID}.metainfo.xml"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/metainfo")
    install(FILES "packaging/icons/hicolor/scalable/apps/${APP_DESKTOP_ID}.svg"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
    install(FILES "packaging/icons/hicolor/256x256/apps/${APP_DESKTOP_ID}.png"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps")
endif()

if(COPY_VERIFIER_DEPLOY_QT)
    qt_generate_deploy_qml_app_script(
        TARGET copy-verifier
        OUTPUT_SCRIPT deploy_script)
    install(SCRIPT "${deploy_script}")
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
set(CPACK_PACKAGE_VENDOR "Juan Miguel Martin")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
include(CPack)
