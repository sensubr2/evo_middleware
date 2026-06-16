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

   set(This Evo_HDI_CDI_SHIM_2_0_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/HAL/)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)

   set(EMPTY_HEADERS_DIRS
        ${BASEDIR}/HDI_CDI_SHIM_2_0/)

   set(EMPTY_HEADERS
        ${BASEDIR}/HDI_CDI_SHIM_2_0/stropts.h
        ${BASEDIR}/HDI_CDI_SHIM_2_0/swconfig.h)

   file(MAKE_DIRECTORY ${EMPTY_HEADERS_DIRS})

   file(GLOB_RECURSE EMPTY_HEADERS_AVAILABLE "${BASEDIR}/*")

   if (EMPTY_HEADERS_AVAILABLE)
       message("Skip already generated headers to avoid rebuild")
       list(REMOVE_ITEM EMPTY_HEADERS ${EMPTY_HEADERS_AVAILABLE})
   endif ()

   if (EMPTY_HEADERS)
       file(TOUCH ${EMPTY_HEADERS})
   endif ()


   if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET})
      message(FATAL_ERROR "${EMPTY_HEADERS_INC_OFFSET} do not exist")
   else()
   if (EMPTY_HEADERS)
       file(TOUCH ${EMPTY_HEADERS})
   endif ()
   endif()

#Added below based on defines used for Bein IVP projects in defines.mk,shim_config.mk and profile.cfg
   add_definitions(
        -DSHIM_CONFIG_DEDICATED_DECODER_EXTERNAL=1
        -DTV_SCART=0
        -DCDI_IOCTL_DEFINITIONS=\"ioctl_magic.h\"
        -DSHIM_CONFIG_SPDIF_CINCH_SUPPORT
        -DSHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT
        -DSPDIF_SUPPORTED
        -DAUDIO_MIXER_SUPPORTED
        -DSHIM_FFV_SUPPORTED
        -DENABLE_AVS_SUPPORT
        -DSHIM_CONFIG_DEDICATED_DECODER_MW=0
        -DSHIM_CONFIG_NUM_SPDIF_DEVICES=2
        -DENABLE_LP64_SUPPORT
        -DSHIM_CONFIG_MAX_NUM_OF_AUDIO_MIXER=1
        -DPCM_PLAYER
        -DSTEREO_AUDIO_CINCH_SUPPORTED
        -DAUDIO_OUT_PUT_SUPPORTED
		-DADAPT_SHIM_2_HDI_4_0
		-DSAT_FRONTEND_SUPPORTED
		-DSHIM_CONFIG_SINGLE_RF_LNB
		-DSHIM_CONFIG_DEMUX_CAPS_REFACTORING
		-DSHIM_CONFIG_NUM_LNB_DEVICES=2
		-DSHIM_MAX_SATELLITE_TUNERS=2
		-DFEATURE_AUDIOOUT_AUDIO_ATTENUATION
		-DSHIM_LOG_ERROR
		-DLOG_ERROR
		-DADAPT_SHIM_2_HDI_4_0
		-DFEATURE_AUDIOOUT_REST_ALL
		-DSHIM_LOG_DEBUG_HIGH
		-DSHIM_LOG_WARNING
		-DLOG_FUNCTION_ENTRY
		-DLOG_FUNCTION_EXIT
		-DSHIM_LOG_INTERNAL_ENTRY
		-DSHIM_LOG_INTERNAL_EXIT
		-DSHIM_LOG_INTERFACE_ENTRY
		-DSHIM_LOG_INTERFACE_EXIT
		-DFEATURE_AUDIOOUT_AUDIO_MUTE
		-DALL_FEATURES
		-DSHIM_CONFIG_TUNER_OPEN_MAX_RETRIES=2
		-DSHIM_CONFIG_TUNER_OPEN_RETRY_DELAY=5
		# HDMI CEC test defines
		-DSHIM_HDMI_SUPPORT
		-DSHIM_HDMI_CEC_SUPPORT
		-DSHIM_HDMI_CEC_SEND_STANDBY_ON_INACTIVE_SOURCE
		-DSHIM_HDMI_CEC_MONITOR_TV_ACTIVE_SOURCE
		-DHDMI_FEATURE_CEC
		-DSHIM_HDMI_L1_TEST
		-DSHIM_HDMI_CEC_DIAGNOSTICS
		# HDMI standby and resolution defines
		-DSHIM_HDMI_STANDBY_SUPPORTED
		-DMAX_HD_RESOLUTION_HEIGHT=1080
		-DMAX_HD_RESOLUTION_WIDTH=1920)

   include_directories(
        code/common/inc/
        ${EMPTY_HEADERS_INC_OFFSET}/HDI_CDI_SHIM_2_0/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/CDI/include/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/nds_include/mor/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/cdi_proxy/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/common/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/digital/digitaloutlet/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/analog/audiooutputs/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/decoders/audio/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/frontend/satellite/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/digital/hdmi/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/digital/spdif/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/graphics/blender/inc/
        ${MOCK_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/
        ${MOCK_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/frontend/satellite/src/
        ${MOCK_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/digital/hdmi/src/
        ${MOCK_FILE_OFFSET})

    set(TEST_FILES
        code/common/src/shim_audioTest.cpp
		code/frontend/satellite/src/shim_satellite_feTest.cpp
		code/outputs/digital/hdmi/src/shim_hdmiTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_audio.c
		${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/frontend/satellite/src/shim_satellite_fe.c
		${SRC_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/digital/hdmi/src/shim_hdmi.c)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/common/src/shim_audio.cpp
		${MOCK_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/frontend/satellite/src/shim_satellite_fe.cpp
		${MOCK_FILE_OFFSET}/HDI_CDI_SHIM_2_0/code/outputs/digital/hdmi/src/shim_hdmi.cpp)

    include(FetchContent)

    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

    FetchContent_MakeAvailable(googletest)

    add_executable(${This}
        ${TEST_FILES}
        ${SOURCE_FILES}
        ${MOCK_FILES})

    target_link_libraries(${This} PUBLIC
        gtest_main
        pthread
        gmock_main
        gmock)

    # Use linker --wrap to redirect ioctl calls to __wrap_ioctl in the HDMI mock
    target_link_options(${This} PRIVATE -Wl,--wrap=ioctl)
