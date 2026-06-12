cmake_minimum_required(VERSION 3.19)
project(PersonalGrowthSystem LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Charts)

qt_standard_project_setup()

qt_add_executable(PersonalGrowthSystem
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    homepage.h homepage.cpp
    personintropage.h personintropage.cpp
    tool/radar.cpp tool/radar.h
    ui/theme.cpp ui/theme.h
    ui/metrics.h
)

target_link_libraries(PersonalGrowthSystem
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Charts
)

install(TARGETS PersonalGrowthSystem
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET PersonalGrowthSystem
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

option(PERSONALGROWTH_BUILD_TESTS "Build PersonalGrowth regression tests" OFF)
if(PERSONALGROWTH_BUILD_TESTS)
    enable_testing()
    qt_add_executable(PersonIntroValuesSmokeTest
        tests/personintro_values_smoke.cpp
        personintropage.cpp
        personintropage.h
        ui/metrics.h
    )
    target_link_libraries(PersonIntroValuesSmokeTest
        PRIVATE
            Qt::Core
            Qt::Widgets
    )
    get_target_property(QT_CORE_RUNTIME Qt6::Core IMPORTED_LOCATION)
    get_filename_component(QT_RUNTIME_DIR "${QT_CORE_RUNTIME}" DIRECTORY)
    add_test(
        NAME personintro_values_smoke
        COMMAND ${CMAKE_COMMAND} -E env
            "QT_QPA_PLATFORM=offscreen"
            "PATH=${QT_RUNTIME_DIR};$ENV{PATH}"
            $<TARGET_FILE:PersonIntroValuesSmokeTest>
    )
endif()
