cmake_minimum_required(VERSION 3.16)

project(ControleAcessoVeiculos VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOMOC_COMPILER_PREDEFINES OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets Sql Svg Quick QuickWidgets Qml Concurrent)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets Sql Svg Quick QuickWidgets Qml Concurrent)

set(APP_SOURCES
    main.cpp
    ui/login/mainform.cpp
    ui/login/mainform.h
    ui/login/mainform.ui
    repositories/userrepository.cpp
    repositories/userrepository.h
    repositories/acessosrepository.cpp
    repositories/acessosrepository.h
    repositories/relatoriosrepository.cpp
    repositories/relatoriosrepository.h
    services/authservice.cpp
    services/authservice.h
    services/authenticateduser.h
    services/accessrevalidationservice.h
    services/accessrevalidationservice.cpp
    services/acessoauditoriaentry.h
    services/acessoregistroinput.h
    services/acessosconsultafilters.h
    services/adminauditservice.h
    services/adminauditservice.cpp
    services/adminusersservice.h
    services/adminusersservice.cpp
    services/adminuserauthorizationservice.h
    services/adminuserauthorizationservice.cpp
    services/useractivitylogger.h
    services/useractivitylogger.cpp
    services/relatoriosfiltros.h
    services/relatoriosresumo.h
    services/relatoriosservice.h
    services/relatoriosservice.cpp
    services/catalogoveiculosservice.h
    services/catalogoveiculosservice.cpp
    models/acessostablemodel.h
    models/acessostablemodel.cpp
    utils/utils.cpp
    utils/utils.h
    validators/validators.cpp
    validators/validators.h
    database/database.cpp
    database/database.h
    ui/inicio/initialform.h
    ui/inicio/initialform.cpp
    ui/relatorios/relatorioswidget.h
    ui/relatorios/relatorioswidget.cpp
    ui/relatorios/relatoriosdashboardmodel.h
    ui/relatorios/relatoriosdashboardmodel.cpp
    ui/Acessos/acessoswidget.h
    ui/Acessos/acessoswidget.cpp
    ui/Acessos/design/topbardesign.h
    ui/Acessos/design/topbardesign.cpp
    ui/Acessos/design/tabentradadesign.h
    ui/Acessos/design/tabentradadesign.cpp
    ui/Acessos/design/catalogovalidationdialog.h
    ui/Acessos/design/catalogovalidationdialog.cpp
    ui/Acessos/design/deleteaccessdialog.h
    ui/Acessos/design/deleteaccessdialog.cpp
    ui/Acessos/design/manualaccessdialog.h
    ui/Acessos/design/manualaccessdialog.cpp
    ui/Acessos/design/consultafiltrospanel.h
    ui/Acessos/design/consultafiltrospanel.cpp
    ui/navigation/navigationcatalog.h
    ui/navigation/navigationcatalog.cpp
    ui/admin/adminuserswidget.h
    ui/admin/adminuserswidget.cpp
    ui/admin/adminauditwidget.h
    ui/admin/adminauditwidget.cpp
    ui/admin/exportselectiondialog.h
    ui/admin/exportselectiondialog.cpp
    controller/acessoscontroller.h
    controller/acessoscontroller.cpp
    resources.qrc
    controller/deskcontroller.h
    controller/deskcontroller.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(ControleAcessoVeiculos
        MANUAL_FINALIZATION
        ${APP_SOURCES}
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET ControleAcessoVeiculos APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(ControleAcessoVeiculos SHARED
            ${APP_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(ControleAcessoVeiculos
            ${APP_SOURCES}
        )
    endif()
endif()

target_link_libraries(
    ControleAcessoVeiculos PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Svg
    Qt${QT_VERSION_MAJOR}::Quick
    Qt${QT_VERSION_MAJOR}::QuickWidgets
    Qt${QT_VERSION_MAJOR}::Qml
    Qt${QT_VERSION_MAJOR}::Concurrent
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.ControleAcessoVeiculos)
endif()
set_target_properties(ControleAcessoVeiculos PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)

enable_testing()
add_subdirectory(tests)

install(TARGETS ControleAcessoVeiculos
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(ControleAcessoVeiculos)
endif()
