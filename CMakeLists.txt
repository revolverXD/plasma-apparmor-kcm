cmake_minimum_required(VERSION 3.20)
project(plasma-apparmor-kcm VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(ECM REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

set(QT_MAJOR_VERSION 6)
set(KDE_INSTALL_USE_QT_SYS_PATHS ON)
include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)

find_package(Qt6 REQUIRED COMPONENTS Core Quick)
find_package(KF6 REQUIRED COMPONENTS CoreAddons KCMUtils I18n)

set(APPARMOR_HELPER_PATH "${KDE_INSTALL_FULL_LIBEXECDIR}/plasma-apparmor-helper")
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/polkit/org.kde.kcm.apparmor.policy.in
    ${CMAKE_CURRENT_BINARY_DIR}/org.kde.kcm.apparmor.policy
    @ONLY
)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
kcmutils_add_qml_kcm(kcm_apparmor
    SOURCES
        src/kcm_apparmor.cpp
)

target_compile_definitions(kcm_apparmor PRIVATE
    APPARMOR_HELPER_PATH="${APPARMOR_HELPER_PATH}"
)

target_link_libraries(kcm_apparmor PRIVATE
    Qt6::Core
    Qt6::Quick
    KF6::CoreAddons
    KF6::KCMUtilsQuick
    KF6::I18n
)

install(PROGRAMS helper/plasma-apparmor-helper
    DESTINATION ${KDE_INSTALL_LIBEXECDIR}
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.kde.kcm.apparmor.policy
    DESTINATION ${KDE_INSTALL_DATADIR}/polkit-1/actions
)
