cmake_minimum_required(VERSION 3.16)

find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Sql)

add_executable(phase35_access_revalidation
    test_access_revalidation.cpp
    ../services/accessrevalidationservice.cpp
)
set_target_properties(phase35_access_revalidation PROPERTIES
    AUTOMOC OFF
    AUTOUIC OFF
    AUTORCC OFF
)

target_include_directories(phase35_access_revalidation PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(phase35_access_revalidation PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
)

add_test(NAME phase35_access_revalidation COMMAND phase35_access_revalidation)

add_executable(phase35_access_revalidation_db
    test_access_revalidation_db.cpp
    ../database/database.cpp
    ../repositories/acessosrepository.cpp
    ../validators/validators.cpp
)
set_target_properties(phase35_access_revalidation_db PROPERTIES
    AUTOMOC OFF
    AUTOUIC OFF
    AUTORCC OFF
)

target_include_directories(phase35_access_revalidation_db PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(phase35_access_revalidation_db PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Sql
)

add_test(NAME phase35_access_revalidation_db COMMAND phase35_access_revalidation_db)

add_executable(phase35_adminaudit_visibility
    test_adminaudit_visibility.cpp
)
set_target_properties(phase35_adminaudit_visibility PROPERTIES
    AUTOMOC OFF
    AUTOUIC OFF
    AUTORCC OFF
)

target_include_directories(phase35_adminaudit_visibility PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(phase35_adminaudit_visibility PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
)

add_test(NAME phase35_adminaudit_visibility COMMAND phase35_adminaudit_visibility)
