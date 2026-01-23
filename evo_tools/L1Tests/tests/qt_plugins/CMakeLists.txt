#############################################################################
#Copyright (c) Synamedia Limited 2025
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
##############################################################################
#
#  File Name    :  CMakeList.txt
#  Version      :
#  Type of file :  CMakefile
#  Description  :  Script to compile L1Test component CPP sources
#                  and libraries into an executable.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
    cmake_minimum_required(VERSION 3.8)

    set(This Evo_qt_plugins_Test)
    project(${This} C CXX)

# Set the path to the Qt5 include dir
    set(QT_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../qt_x86-64_libs/include)

    if (NOT EXISTS ${QT_INCLUDE_DIR})
        message(FATAL_ERROR "${QT_INCLUDE_DIR} do not exist")
    endif()

#  Set Qt5 libs path
set(QT_LIBS_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../../qt_x86-64_libs/lib)
    if (NOT EXISTS ${QT_LIBS_PATH})
        message(FATAL_ERROR "${QT_LIBS_PATH} do not exist")
    endif()

    set(CMAKE_C_STANDARD 99)
    set(CMAKE_CXX_STANDARD 14)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    set(TEST_FILE_OFFSET ./)
    set(SRC_FILE_OFFSET ../../../../../..)
    set(INC_FILE_OFFSET ../../../../..)
    set(MOCK_FILE_OFFSET ../../../mocks)
    set(QT_MOC_FILES_OFFSET ../../../qt_moc_files)

    include_directories(
        # Mock directories FIRST to override real Qt headers
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/
        ${MOCK_FILE_OFFSET}/qt_plugins/qtsystem-plugin/src/
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/interface/
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/adaptor/
        ${MOCK_FILE_OFFSET}
        # Then original include directories
        ${INC_FILE_OFFSET}/qt_glue/system/include/
        ${QT_INCLUDE_DIR}
        ${QT_INCLUDE_DIR}/QtCore/
        ${QT_INCLUDE_DIR}/QtQml/
        ${QT_INCLUDE_DIR}/QtNetwork/
        ${INC_FILE_OFFSET}/qt_plugins/qtsystem-plugin/src/
        ${INC_FILE_OFFSET}/qt_plugins/qt_notifications/interface/
        ${INC_FILE_OFFSET}/qt_plugins/qt_notifications/adaptor/)

    set(TEST_FILES
        qtsystem-plugin/src/commercial_icon_infoTest.cpp
        qtsystem-plugin/src/ott_bundle_infoTest.cpp
        qtsystem-plugin/src/standbyTest.cpp
        qtsystem-plugin/src/signalqualityTest.cpp
        qtsystem-plugin/src/broadcaster_network_tune_timerTest.cpp
        qt_notifications/interface/notificationTest.cpp
        qt_notifications/adaptor/transient_signalstatus_notifier_implTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/code/qt_plugins/qtsystem-plugin/src/commercial_icon_info.cpp
        ${SRC_FILE_OFFSET}/code/qt_plugins/qtsystem-plugin/src/ott_bundle_info.cpp
        ${SRC_FILE_OFFSET}/code/qt_plugins/qtsystem-plugin/src/standby.cpp
        ${SRC_FILE_OFFSET}/code/qt_plugins/qtsystem-plugin/src/signalquality.cpp
        ${SRC_FILE_OFFSET}/code/qt_plugins/qtsystem-plugin/src/broadcaster_network_tune_timer.cpp
        ${SRC_FILE_OFFSET}/code/qt_plugins/qt_notifications/interface/notification.cpp
        ${SRC_FILE_OFFSET}/code/qt_plugins/qt_notifications/adaptor/transient_signalstatus_notifier_impl.cpp)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/qt_plugins/qtsystem-plugin/src/qtsystem_plugin.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qtsystem-plugin/src/commercial_icon_infoMock.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qtsystem-plugin/src/ott_bundle_infoMock.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qtsystem-plugin/src/standbyMock.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qtsystem-plugin/src/signalqualityMock.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qtsystem-plugin/src/broadcaster_network_tune_timerMock.cpp
        # notification_interface.cpp, moc_notification.cpp, moc_notification_interface.cpp files
        # are auto generated during target build and are available at
        # build\aophysb3_IVP\CMAF\release\components\qt_plugins\qt_notifications\interface
        # it has minimal extra code changes to mock QtDBus, QDBusAbstractInterface
        # and QDBusConnection, which needs to be maintained.
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/interface/notification_interface.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/interface/moc_notification.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/interface/moc_notification_interface.cpp

        # New mock files for transient signal status notifier testing,
        # auto generated during target build at CMAF\release\components\qt_plugins\qt_notifications
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/adaptor/notification_adaptor.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/adaptor/moc_notification_adaptor.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/adaptor/moc_transient_signalstatus_notifier_impl.cpp

        # generated mock classes for QtDBus with Q_OBJECT
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/QDBusConnection.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/QDBusAbstractAdaptor.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/moc_QDBusAbstractAdaptor.cpp)

    include(FetchContent)

    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

    FetchContent_MakeAvailable(googletest)

    link_directories(${QT_LIBS_PATH})

    add_executable(${This}
        ${TEST_FILES}
        ${SOURCE_FILES}
        ${MOCK_FILES})

# Set rpath to avoid exporting LD_LIBRARY_PATH
    set_target_properties(${This} PROPERTIES
        BUILD_RPATH "${QT_LIBS_PATH}"
        INSTALL_RPATH "$ORIGIN"
        INSTALL_RPATH_USE_LINK_PATH TRUE
    )

    target_link_libraries(${This} PUBLIC
        gtest_main
        pthread
        gmock_main
        gmock
        Qt5Core)

