cmake_minimum_required(VERSION 3.19)
project(PersonalGrowthSystem LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Charts Multimedia Network Sql)

qt_standard_project_setup()

if(MSVC)
    add_compile_options(/utf-8)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

qt_add_executable(PersonalGrowthSystem
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    auth/authstore.h auth/authstore.cpp
    auth/startuppolicy.h auth/startuppolicy.cpp
    auth/authwindow.h auth/authwindow.cpp
    ai/aiengine.h ai/aiengine.cpp
    database/mysqlconnection.h database/mysqlconnection.cpp
    homepage.h homepage.cpp
    settingpage.h settingpage.cpp
    settings/settingsstore.h settings/settingsstore.cpp
    settings/settingspaths.h settings/settingspaths.cpp
    settings/reminderservice.h settings/reminderservice.cpp
    settings/settingsbackupservice.h settings/settingsbackupservice.cpp
    settings/settingcontrols.h settings/settingcontrols.cpp
    settings/settingdialogs.h settings/settingdialogs.cpp
    personintropage.h
    personintropage_p.h
    personintropage.cpp
    pages/personintrooverviewpage.h pages/personintrooverviewpage.cpp
    pages/personintrostorypage.h pages/personintrostorypage.cpp
    pages/personintrovaluespage.h pages/personintrovaluespage.cpp
    pages/personintrohealthpage.h pages/personintrohealthpage.cpp
    pages/personintroaiinsightpage.h pages/personintroaiinsightpage.cpp
    pages/aicounselingpage.h pages/aicounselingpage.cpp
    pages/personintrovaluescontrols_p.h
    pages/personintrohealthcontrols_p.h
    personintrostyle.cpp
    tool/radar.cpp tool/radar.h
    ui/theme.cpp ui/theme.h
    ui/metrics.h
)

target_include_directories(PersonalGrowthSystem PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(PersonalGrowthSystem
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Charts
        Qt::Multimedia
        Qt::Network
        Qt::Sql
)
if(WIN32)
    target_link_libraries(PersonalGrowthSystem PRIVATE winmm)
endif()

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

# 回归测试默认关闭，避免普通 Qt Creator 工程显示多个可执行目标。
# 需要执行测试时，可在独立构建目录中显式传入
# -DPERSONALGROWTH_BUILD_TESTS=ON，不会污染日常 Debug 配置。
option(PERSONALGROWTH_BUILD_TESTS "Build PersonalGrowth regression tests" OFF)
mark_as_advanced(PERSONALGROWTH_BUILD_TESTS)
if(PERSONALGROWTH_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
    qt_add_executable(AuthStoreSmokeTest
        tests/authstore_smoke.cpp
        auth/authstore.h auth/authstore.cpp
        database/mysqlconnection.h database/mysqlconnection.cpp
    )
    target_include_directories(AuthStoreSmokeTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(AuthStoreSmokeTest PRIVATE Qt::Core Qt::Network Qt::Sql)
    get_target_property(AUTH_QT_CORE_RUNTIME Qt6::Core IMPORTED_LOCATION)
    get_filename_component(AUTH_QT_RUNTIME_DIR "${AUTH_QT_CORE_RUNTIME}" DIRECTORY)
    add_test(
        NAME authstore_smoke
        COMMAND ${CMAKE_COMMAND} -E env
            "PATH=${AUTH_QT_RUNTIME_DIR};$ENV{PATH}"
            $<TARGET_FILE:AuthStoreSmokeTest>
    )

    qt_add_executable(AuthWindowSmokeTest
        tests/authwindow_smoke.cpp
        auth/authstore.h auth/authstore.cpp
        auth/authwindow.h auth/authwindow.cpp
        database/mysqlconnection.h database/mysqlconnection.cpp
        settings/settingsstore.h settings/settingsstore.cpp
    )
    target_include_directories(AuthWindowSmokeTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(
        AuthWindowSmokeTest
        PRIVATE Qt::Core Qt::Widgets Qt::Network Qt::Sql Qt::Test
    )
    add_test(
        NAME authwindow_smoke
        COMMAND ${CMAKE_COMMAND} -E env
            "QT_QPA_PLATFORM=offscreen"
            "PATH=${AUTH_QT_RUNTIME_DIR};$ENV{PATH}"
            $<TARGET_FILE:AuthWindowSmokeTest>
    )

    qt_add_executable(StartupPolicySmokeTest
        tests/startuppolicy_smoke.cpp
        auth/startuppolicy.h auth/startuppolicy.cpp
    )
    target_include_directories(StartupPolicySmokeTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(StartupPolicySmokeTest PRIVATE Qt::Core)
    add_test(
        NAME startuppolicy_smoke
        COMMAND ${CMAKE_COMMAND} -E env
            "PATH=${AUTH_QT_RUNTIME_DIR};$ENV{PATH}"
            $<TARGET_FILE:StartupPolicySmokeTest>
    )

    qt_add_executable(PersonIntroValuesSmokeTest
        tests/personintro_values_smoke.cpp
        personintropage.cpp
        pages/personintrooverviewpage.h pages/personintrooverviewpage.cpp
        pages/personintrostorypage.h pages/personintrostorypage.cpp
        pages/personintrovaluespage.h pages/personintrovaluespage.cpp
        pages/personintrohealthpage.h pages/personintrohealthpage.cpp
        pages/personintroaiinsightpage.h pages/personintroaiinsightpage.cpp
        ai/aiengine.h ai/aiengine.cpp
        pages/personintrovaluescontrols_p.h
        pages/personintrohealthcontrols_p.h
        personintrostyle.cpp
        personintropage.h
        personintropage_p.h
        settings/settingsstore.h settings/settingsstore.cpp
        settings/settingspaths.h settings/settingspaths.cpp
        ui/metrics.h
    )
    target_link_libraries(PersonIntroValuesSmokeTest
        PRIVATE
            Qt::Core
            Qt::Widgets
            Qt::Test
    )
    target_include_directories(PersonIntroValuesSmokeTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    get_target_property(QT_CORE_RUNTIME Qt6::Core IMPORTED_LOCATION)
    get_filename_component(QT_RUNTIME_DIR "${QT_CORE_RUNTIME}" DIRECTORY)
    add_test(
        NAME personintro_values_smoke
        COMMAND ${CMAKE_COMMAND} -E env
            "QT_QPA_PLATFORM=offscreen"
            "PATH=${QT_RUNTIME_DIR};$ENV{PATH}"
            $<TARGET_FILE:PersonIntroValuesSmokeTest>
    )

    qt_add_executable(PersonIntroHealthSmokeTest
        tests/personintro_health_smoke.cpp
        homepage.h homepage.cpp
        personintropage.cpp
        pages/personintrooverviewpage.h pages/personintrooverviewpage.cpp
        pages/personintrostorypage.h pages/personintrostorypage.cpp
        pages/personintrovaluespage.h pages/personintrovaluespage.cpp
        pages/personintrohealthpage.h pages/personintrohealthpage.cpp
        pages/personintroaiinsightpage.h pages/personintroaiinsightpage.cpp
        ai/aiengine.h ai/aiengine.cpp
        pages/personintrovaluescontrols_p.h
        pages/personintrohealthcontrols_p.h
        personintrostyle.cpp
        personintropage.h
        personintropage_p.h
        settings/settingsstore.h settings/settingsstore.cpp
        tool/radar.h tool/radar.cpp
        ui/theme.h ui/theme.cpp
        ui/metrics.h
    )
    target_link_libraries(PersonIntroHealthSmokeTest
        PRIVATE
            Qt::Core
            Qt::Widgets
            Qt::Charts
            Qt::Network
            Qt::Test
    )
    # 主题模块使用从工程根目录开始的稳定 include 路径，测试目标需与主程序保持一致。
    target_include_directories(PersonIntroHealthSmokeTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(
        NAME personintro_health_smoke
        COMMAND ${CMAKE_COMMAND} -E env
            "QT_QPA_PLATFORM=offscreen"
            "PATH=${QT_RUNTIME_DIR};$ENV{PATH}"
            $<TARGET_FILE:PersonIntroHealthSmokeTest>
    )

    qt_add_executable(SettingPageSmokeTest
        tests/settingpage_smoke.cpp
        settingpage.cpp settingpage.h
        settings/settingsstore.h settings/settingsstore.cpp
        settings/settingspaths.h settings/settingspaths.cpp
        settings/reminderservice.h settings/reminderservice.cpp
        settings/settingsbackupservice.h settings/settingsbackupservice.cpp
        settings/settingcontrols.h settings/settingcontrols.cpp
        settings/settingdialogs.h settings/settingdialogs.cpp
        ui/theme.h ui/theme.cpp
        ui/metrics.h
    )
    target_link_libraries(SettingPageSmokeTest
        PRIVATE
            Qt::Core
            Qt::Widgets
            Qt::Multimedia
            Qt::Test
    )
    if(WIN32)
        target_link_libraries(SettingPageSmokeTest PRIVATE winmm)
    endif()
    target_include_directories(SettingPageSmokeTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(
        NAME settingpage_smoke
        COMMAND ${CMAKE_COMMAND} -E env
            "QT_QPA_PLATFORM=offscreen"
            "PATH=${QT_RUNTIME_DIR};$ENV{PATH}"
            $<TARGET_FILE:SettingPageSmokeTest>
    )

    qt_add_executable(AiPagesSmokeTest
        tests/ai_pages_smoke.cpp
        pages/aicounselingpage.h pages/aicounselingpage.cpp
        ai/aiengine.h ai/aiengine.cpp
        personintropage.cpp
        pages/personintrooverviewpage.h pages/personintrooverviewpage.cpp
        pages/personintrostorypage.h pages/personintrostorypage.cpp
        pages/personintrovaluespage.h pages/personintrovaluespage.cpp
        pages/personintrohealthpage.h pages/personintrohealthpage.cpp
        pages/personintroaiinsightpage.h pages/personintroaiinsightpage.cpp
        pages/personintrovaluescontrols_p.h
        pages/personintrohealthcontrols_p.h
        personintrostyle.cpp
        personintropage.h
        personintropage_p.h
        ui/theme.h ui/theme.cpp
        ui/metrics.h
        settings/settingsstore.h settings/settingsstore.cpp
        settings/settingspaths.h settings/settingspaths.cpp
    )
    target_link_libraries(AiPagesSmokeTest
        PRIVATE
            Qt::Core
            Qt::Widgets
            Qt::Charts
            Qt::Network
            Qt::Test
    )
    target_include_directories(AiPagesSmokeTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(
        NAME ai_pages_smoke
        COMMAND ${CMAKE_COMMAND} -E env
            "QT_QPA_PLATFORM=offscreen"
            "PATH=${QT_RUNTIME_DIR};$ENV{PATH}"
            $<TARGET_FILE:AiPagesSmokeTest>
    )

    qt_add_executable(MainWindowAiNavigationSmokeTest
        tests/mainwindow_ai_navigation_smoke.cpp
        mainwindow.cpp mainwindow.h
        homepage.h homepage.cpp
        settingpage.cpp settingpage.h
        settings/settingsstore.h settings/settingsstore.cpp
        settings/settingspaths.h settings/settingspaths.cpp
        settings/reminderservice.h settings/reminderservice.cpp
        settings/settingsbackupservice.h settings/settingsbackupservice.cpp
        settings/settingcontrols.h settings/settingcontrols.cpp
        settings/settingdialogs.h settings/settingdialogs.cpp
        pages/aicounselingpage.h pages/aicounselingpage.cpp
        ai/aiengine.h ai/aiengine.cpp
        personintropage.cpp
        pages/personintrooverviewpage.h pages/personintrooverviewpage.cpp
        pages/personintrostorypage.h pages/personintrostorypage.cpp
        pages/personintrovaluespage.h pages/personintrovaluespage.cpp
        pages/personintrohealthpage.h pages/personintrohealthpage.cpp
        pages/personintroaiinsightpage.h pages/personintroaiinsightpage.cpp
        pages/personintrovaluescontrols_p.h
        pages/personintrohealthcontrols_p.h
        personintrostyle.cpp
        personintropage.h
        personintropage_p.h
        tool/radar.cpp tool/radar.h
        ui/theme.cpp ui/theme.h
        ui/metrics.h
    )
    target_include_directories(MainWindowAiNavigationSmokeTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(MainWindowAiNavigationSmokeTest
        PRIVATE
            Qt::Core
            Qt::Widgets
            Qt::Charts
            Qt::Multimedia
            Qt::Network
            Qt::Test
    )
    if(WIN32)
        target_link_libraries(MainWindowAiNavigationSmokeTest PRIVATE winmm)
    endif()
    add_test(
        NAME mainwindow_ai_navigation_smoke
        COMMAND ${CMAKE_COMMAND} -E env
            "QT_QPA_PLATFORM=offscreen"
            "PATH=${QT_RUNTIME_DIR};$ENV{PATH}"
            $<TARGET_FILE:MainWindowAiNavigationSmokeTest>
    )
endif()
