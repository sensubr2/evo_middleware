#############################################################################
#Copyright (c) Synamedia Limited 2025
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Limited without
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

    set(This Evo_cmaf_ib_Test)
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
    set(INC_FILE_OFFSET ../../../../../..)
    set(MOCK_FILE_OFFSET ../../../mocks)

    add_definitions(-DENABLE_CRASH_REPORTING
    -DDISABLE_CMAF_LOGS
    -DL1_TEST_BUILD
    -DSAFEC_LIB_SUPPORT
    -DENABLE_CONVIVA
    -DPLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH="/tmp/crashinfo.txt")

    # Force compiler to prioritize mock headers over real ones
    add_compile_options(-I${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service)

    include_directories(
        # Qt directories FIRST
        ${QT_INCLUDE_DIR}
        ${QT_INCLUDE_DIR}/QtCore/
        ${QT_INCLUDE_DIR}/QtNetwork/
        ${QT_INCLUDE_DIR}/QtTest/
        # Test-specific headers to override production headers
        BEFORE SYSTEM
        ${TEST_FILE_OFFSET}/services/logging_service/include/
        # Mock directories to override real headers
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/
        ${MOCK_FILE_OFFSET}/ciscosafec/
        ${MOCK_FILE_OFFSET}
        ${MOCK_FILE_OFFSET}/Processes/common/
        # Then original include directories
        ${INC_FILE_OFFSET}/code/evo_middleware/cmaf/logging_service/src
        ${INC_FILE_OFFSET}/code/evo_middleware/cmaf/logging_service/third_party/conviva/src/include
        ${INC_FILE_OFFSET}/code/ciscosafec/include/
        ${INC_FILE_OFFSET}/code/evo_middleware/system/Processes/common)

    set(TEST_FILES
        services/logging_service/IVPALoggingProxyTest.cpp
        services/logging_service/ConvivaPlatformIntegrationTest.cpp
        services/logging_service/ConvivaLoggingProxyTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/code/evo_middleware/cmaf/logging_service/src/IVPALoggingProxy.cpp
        ${SRC_FILE_OFFSET}/code/evo_middleware/cmaf/logging_service/src/ConvivaPlatformIntegration.cpp
        ${SRC_FILE_OFFSET}/code/evo_middleware/cmaf/logging_service/src/ConvivaLoggingProxy.cpp)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/IVPALoggingProxyMoc.cpp
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/ConvivaPlatformIntegrationMoc.cpp
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/ConvivaLoggingProxyMoc.cpp
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/ConvivaNetworkReplyHandlerMoc.cpp
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/ConvivaCCLMock.cpp
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/ServiceMock.cpp
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/ServiceMockMoc.cpp
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/Service.cpp
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/ServiceMoc.cpp
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/LoggingServiceMock.cpp
        ${MOCK_FILE_OFFSET}/cmaf_ib/services/logging_service/LoggingServiceMockMoc.cpp

        # SafeC library mocks
        ${MOCK_FILE_OFFSET}/ciscosafec/ciscosafecCommonMock.cpp

        # generated mock classes for QtDBus with Q_OBJECT
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/QDBusConnection.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/QDBusAbstractAdaptor.cpp
        ${MOCK_FILE_OFFSET}/qt_plugins/qt_notifications/moc_QDBusAbstractAdaptor.cpp)

    include(FetchContent)

    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

    FetchContent_MakeAvailable(googletest)

    link_directories(${QT_LIBS_PATH})

    # Find SSL libraries in QT_LIBS_PATH
    find_library(OPENSSL_SSL_LIB NAMES ssl libssl libssl.so.1.0.0 HINTS ${QT_LIBS_PATH})
    find_library(OPENSSL_CRYPTO_LIB NAMES crypto libcrypto libcrypto.so.1.0.0 HINTS ${QT_LIBS_PATH})

    if(OPENSSL_SSL_LIB)
        message(STATUS "Found libssl: ${OPENSSL_SSL_LIB}")
    else()
        message(WARNING "libssl not found in ${QT_LIBS_PATH}")
    endif()

    if(OPENSSL_CRYPTO_LIB)
        message(STATUS "Found libcrypto: ${OPENSSL_CRYPTO_LIB}")
    else()
        message(WARNING "libcrypto not found in ${QT_LIBS_PATH}")
    endif()

    add_executable(${This}
        ${TEST_FILES}
        ${SOURCE_FILES}
        ${MOCK_FILES})  # MOC files now included in MOCK_FILES

    # Set rpath to include SSL and custom library paths
    set_target_properties(${This} PROPERTIES
        BUILD_RPATH "${QT_LIBS_PATH}"
        INSTALL_RPATH "${QT_LIBS_PATH}:$ORIGIN"
        INSTALL_RPATH_USE_LINK_PATH TRUE
    )

    target_link_libraries(${This} PUBLIC
        gtest_main
        pthread
        gmock_main
        gmock
        ${OPENSSL_SSL_LIB}
        ${OPENSSL_CRYPTO_LIB}
        Qt5Core
        Qt5Network
        Qt5Test)
