#############################################################################
#  Copyright (c) 2020  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##################################################################################
#
#  File Name    :  defines.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define compiler options
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  PROJECT_FEATURE      Exported project specific compiler defines
#
##############################################################################

######################## Features list #############################

ifeq ($(DAI_BUILD_TYPE),debug)
COMPONENT_CC_DEFINES += BUILD_TYPE_DEBUG
endif

ifeq ($(DAI_BUILD_TYPE),release)
COMPONENT_CC_DEFINES += BUILD_TYPE_RELEASE
endif

ifeq ($(DAI_BUILD_TYPE),release_dbg)
COMPONENT_CC_DEFINES += BUILD_TYPE_RELEASE_DBG
endif

ifeq ($(DAI_BUILD_TYPE),release_probe)
COMPONENT_CC_DEFINES += BUILD_TYPE_RELEASE_PROBE
endif

# ---------------------------------------------------------------------------------------------------------
# Probe diagnostic feature is enabled for all build variants like (release, debug, release_probe etc.).
# But Probe diagnostic feature is disabled if we are building for component test apps except sdk-probe test app.
# Probe diagnostic feature is enabled for sdk-probe test app.
# ----------------------------------------------------------------------------------------------------------
ifneq ($(DAI_COMP_TEST_BUILD),TRUE)
COMPONENT_CC_DEFINES += DAI_ENABLE_PROBE_DIAGNOSTICS
endif

ifeq ($(DAI_COMP_TEST_PROBE_BUILD),TRUE)
COMPONENT_CC_DEFINES += DAI_ENABLE_PROBE_DIAGNOSTICS
COMPONENT_CC_DEFINES += DAI_ENABLE_MPL_PROFILE
COMPONENT_CC_DEFINES += DAI_ENABLE_PROBE_THREAD_STATE
ifneq ($(DAI_BUILD_TYPE),release)
COMPONENT_CC_DEFINES += DAI_ENABLE_PROBE_LOG_EVENTS
endif
endif

ifeq ($(DAI_COMP_TEST_MPL_BUILD),TRUE)
COMPONENT_CC_DEFINES += DAI_ENABLE_MPL_PROFILE
endif

# --------------------------------------------------
# Probe features memman pool profiling, thread info debug, stack profiling are enabled for all non-release builds.
# They are also enabled for all test apps.
# Probe features os profiling, dai-probe prints are enabled for all non-release builds except test apps.
# --------------------------------------------------
ifneq ($(DAI_BUILD_TYPE),release)
#Common Define used to enable Printing Probe loggings such as Memory Pool, Mem proc fs, Thread and MPL Profiling information on console
COMPONENT_CC_DEFINES += DAI_PROBE_ENABLE_LOGGING
COMPONENT_CC_DEFINES += DAI_MEMMAN_POOL_DEBUG
COMPONENT_CC_DEFINES += DAI_THREAD_INFO_DEBUG
ifneq ($(DAI_COMP_TEST_BUILD),TRUE)
COMPONENT_CC_DEFINES += DAI_ENABLE_DAI_OS_PROFILING
COMPONENT_CC_DEFINES += DAI_ENABLE_PROBE_LOG_EVENTS
# Commented for now. Will be enabled when whole functionality become available
#COMPONENT_CC_DEFINES += DAI_ENABLE_MPL_PROFILE
endif
endif

# --------------------------------------------------------------------------------------------------------------------------------------------------------
# DAI_ENABLE_PROBE_STATS build option is used to display probe stats such as Thread Stack, Memroy pools and Proc FS info on IRIS Diagnostics screen
# By default this option will be disabled for all build types and probe statistic info will not be displayed on IRIS Diagnostics screen.
# USAGE : To enable or disable, export below options while doing dai-sdk build
# export DAI_ENABLE_PROBE_STATS=ON  --> To enable displaying probe stats such as Thred stack, memory pools and Proc FS info on IRIS Diagnostics screen.
# export DAI_ENABLE_PROBE_STATS=OFF --> To disable displaying probe stats on IRIS Diagnostics screen.
# NOTE: By default this build option will be disabled for all builds types and component test builds except DAI_PROBE test build
# --------------------------------------------------------------------------------------------------------------------------------------------------------
ifneq ($(DAI_COMP_TEST_BUILD),TRUE)
ifeq ($(DAI_ENABLE_PROBE_STATS),ON)
COMPONENT_CC_DEFINES += DAI_ENABLE_PROBE_STATS
COMPONENT_CC_DEFINES += DAI_MEMMAN_POOL_DEBUG
COMPONENT_CC_DEFINES += DAI_THREAD_INFO_DEBUG
endif
endif

ifeq ($(DAI_COMP_TEST_PROBE_BUILD),TRUE)
ifeq ($(DAI_ENABLE_PROBE_STATS),ON)
COMPONENT_CC_DEFINES += DAI_ENABLE_PROBE_STATS
COMPONENT_CC_DEFINES += DAI_MEMMAN_POOL_DEBUG
COMPONENT_CC_DEFINES += DAI_THREAD_INFO_DEBUG
endif
endif

ifneq ($(DAI_BUILD_TYPE),release)
COMPONENT_CC_DEFINES += DAI_ENABLE_MPL_TEST_FRAMEWORK
endif

ifeq (LINUX_PC, $(findstring LINUX_PC, $(DAI_PLATFORM)))
COMPONENT_CC_DEFINES += DAI_ENABLE_STANDALONE_BUILD
# 'dai-sdk' defaults to realtime scheduling policy 'SCHED_RR' for its threads.
# But tests running on build PC, setting 'SCHED_RR' requires root permission
# so below define disables using 'SCHED_RR'.
COMPONENT_CC_DEFINES += DAI_DISABLE_REALTIME_THREAD_SCHEDULING
endif

# --------------------------------------------------------------------------------
# DAI_SDK_IP_SUPPORT build option is used to Enable functionalities such as
# IP downloading using VAST, HTTP and Network monitoring
# USAGE : To enable or disable, export below options while doing dai-sdk build
# export DAI_SDK_IP_SUPPORT=ON  --> To enable IP support
# export DAI_SDK_IP_SUPPORT=OFF --> To disable IP support
# NOTE:By default this option will be disabled for all build types
# --------------------------------------------------------------------------------
ifeq ($(DAI_SDK_IP_SUPPORT),ON)
  COMPONENT_CC_DEFINES += DAI_SDK_ENABLE_IP_SUPPORT

  # Use DAI SDK HTTP and XML Wrapper code for all component test builds
  ifeq ($(DAI_COMP_TEST_BUILD),TRUE)
    export ENABLE_DAI_SDK_HTTP_WRAPPER=ON
    export ENABLE_DAI_SDK_XML_WRAPPER=ON
    export ENABLE_DAI_HTTP_SSL=ON
  endif

  # Add CC Define for HTTP to control the HTTP Wrapper Code
  ifeq ($(ENABLE_DAI_SDK_HTTP_WRAPPER),ON)
    COMPONENT_CC_DEFINES += ENABLE_DAI_SDK_HTTP_WRAPPER
  endif
  # Add CC Define for XML to control XML Wrapper Code
  ifeq ($(ENABLE_DAI_SDK_XML_WRAPPER),ON)
    COMPONENT_CC_DEFINES += ENABLE_DAI_SDK_XML_WRAPPER
  endif

  # Add CC Define for HTTPS SUPPORT Code
  ifeq ($(ENABLE_DAI_HTTP_SSL),ON)
    COMPONENT_CC_DEFINES += DAI_HTTP_USE_SSL
  endif

endif

# --------------------------------------------------------------------------------
# IRIS_SDK_BUILD_MODE is used to build the sdk different functional modes
# It supports three build modes (DTH, IP , HYBRID)
# Default build variant will be set as DTH
# User can choose the required build mode by exporting IRIS_SDK_BUILD_MODE option
# For DTH    - export IRIS_SDK_BUILD_MODE=DTH and IRIS_SDK_BUILD_MODE_DTH is ON
# For IP     - export IRIS_SDK_BUILD_MODE=IP and IRIS_SDK_BUILD_MODE_IP is ON
# For HYBRID - export IRIS_SDK_BUILD_MODE=HYBRID and IRIS_SDK_BUILD_MODE_HYBRID is ON
#
# --------------------------------------------------------------------------------

ifeq ($(IRIS_SDK_BUILD_MODE_DTH),ON)
  COMPONENT_CC_DEFINES += ENABLE_IRIS_SDK_DTH_SUPPORT
else ifeq ($(IRIS_SDK_BUILD_MODE_IP),ON)
  COMPONENT_CC_DEFINES += ENABLE_IRIS_SDK_IP_SUPPORT
else ifeq ($(IRIS_SDK_BUILD_MODE_HYBRID),ON)
  COMPONENT_CC_DEFINES += ENABLE_IRIS_SDK_DTH_SUPPORT
  COMPONENT_CC_DEFINES += ENABLE_IRIS_SDK_IP_SUPPORT
  COMPONENT_CC_DEFINES += ENABLE_IRIS_HYBRID_SUPPORT
else
  #default build is DTH
  COMPONENT_CC_DEFINES += ENABLE_IRIS_SDK_DTH_SUPPORT
endif

###################
# End of Makefile #
###################


