#############################################################################
#  Copyright (c) 2006  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile information_services SIM library component C
#                  sources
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
COMPONENTS_DIR := ../../../../
COMPONENT_NAME:=avcu_test
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include src.mk

ifeq ($(NDS_BUILD_SYSTEM),FUSION)
AVCU_COMPONENT_PATH:=misc_libraries/avcu
# Add in a dependency on CppUTest tests
install:: ExecuteCppUTestHarness
else
ifeq ($(NDS_BUILD_SYSTEM),EVOLUTION)
AVCU_COMPONENT_PATH:=AVCU
endif
endif

# This is where we expect a cross-compiled version of CppUTest to be.
CPPUTEST_HOME=$(NDS_ROOT)/../../../SYSTEM_BIN/CppUTest-3.8-i686-nptl-linux-gnu

CPPUTEST_EXES=cpputest/abr_wrapper/abr_wrapper_micro_test_tests \
			  cpputest/avcu_cdm_statemachine/avcu_cdm_statemachine_micro_test_tests \
			  cpputest/avcu_cdm_server/avcu_cdm_server_micro_test_tests \
			  cpputest/avcu_cdm_client/avcu_cdm_client_micro_test_tests \
			  cpputest/avcu_cdm_server_ipc/avcu_cdm_server_ipc_micro_test_tests \
			  cpputest/avcu_cdm_decrypter/avcu_cdm_decrypter_micro_test_tests \
			  cpputest/avcu_api/avcu_api_micro_test_tests \
			  cpputest/avcu_cdm_api/avcu_cdm_api_micro_test_tests

.PHONY: ExecuteCppUTestHarness
ExecuteCppUTestHarness:
ifeq (NDS_INTEL_X86_LNUX_MRFUSION_01,$(NDS_PLATFORM))
ifneq (,$(wildcard $(CPPUTEST_HOME)))
	@echo ++++++++++++++++++++++++++++++++++++++++++++++++++ Going to compile CppUTest tests ++++++++++++++++++++++++++++++++++++++++++++++++++
	@echo
	@echo
	$(MAKE) -C cpputest CC=$(LOCAL_PLATFORM_CC) CXX=$(LOCAL_PLATFORM_CPP) AR=$(LOCAL_PLATFORM_AR) LD=$(LOCAL_PLATFORM_LD) LD_LIBRARY_PATH=$(NDS_ROOT)/../../../SYSTEM_BIN_3/i686_nptl_gcc_x86_linux_01/i686-nptl-linux-gnu/sysroot/lib CPPUTEST_HOME=$(CPPUTEST_HOME) all_no_tests
	if [ ! -d $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin ]; then\
		mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin; \
	fi
	cp -f $(CPPUTEST_EXES) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin
	@echo
	@echo
	@echo ++++++++++++++++++++++++++++++++++++++++++++++++++ Finished compiling CppUTest tests ++++++++++++++++++++++++++++++++++++++++++++++++++
	@echo
else
	@echo !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! $(CPPUTEST_HOME) not available - unable to compile CppUTest tests !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
endif
else
	@echo !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! Not building for vSTB - unable to compile CppUTest tests !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
endif


# FFMPEG_SOURCE_BASE is defined by the avcu_build.sh / makecomponent.sh

COMPONENT_INCLUDE_PATHS :=
#For new system composite
FFMPEG_OUTPUT_DIR=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(COMPONENT_NAME))/components/misc_libraries/avcu/src/server/ffmpeg_libs
#FFMPEG_OUTPUT_DIR=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/misc_libraries/avcu/src/$(NDS_BUILD_TYPE_DEFAULT)/ffmpeg_libs

ifeq ($(STANDALONE), YES)
	COMPONENT_CC_DEFINES += AVCU_STANDALONE
	COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/server/wrappers
endif

ifeq ($(ENABLE_TEST_DECODING), YES)
	COMPONENT_CC_DEFINES += ENABLE_TEST_DECODING
endif

ifeq ($(MEM_ANALYZER), YES)
	COMPONENT_CC_DEFINES += ANALYZE_MEMORY_USAGE
endif

ifeq ($(TIMING_ANALYZER), YES)
	COMPONENT_CC_DEFINES += ANALYZE_TIMING
endif

COMPONENT_INCLUDE_PATHS += $(FFMPEG_OUTPUT_DIR)
COMPONENT_INCLUDE_PATHS += $(FFMPEG_OUTPUT_DIR)/libavformat
COMPONENT_INCLUDE_PATHS += $(FFMPEG_OUTPUT_DIR)/libavcodec
COMPONENT_INCLUDE_PATHS += $(FFMPEG_OUTPUT_DIR)/libavutil
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)/libavformat
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)/libavcodec
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)/libavutil

ifeq ($(FFMPEG_SOURCE_BASE), ffmpeg)
COMPONENT_INCLUDE_PATHS += $(FFMPEG_OUTPUT_DIR)/libavcore
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(AVCU_COMPONENT_PATH)/src/server/$(FFMPEG_SOURCE_BASE)/libavcore
endif

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/server/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/common
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/avcu/src/server/abr_wrapper/inc/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/common_middleware/xipc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/../../../../FUSIONOS_INPUT_DEL_5/DEL_UPCH_SAMVGW_INTELGRV_LNUX_01/CDI_Drivers/cdi_common/include/issue14

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/abr/inc





COMPONENT_SOURCE_LIBRARIES = avcu_server
COMPONENT_SOURCE_LIBRARIES += tools_cunit
COMPONENT_SOURCE_LIBRARIES += sr_pdm_mock
COMPONENT_SOURCE_LIBRARIES+=abr

include $(NDS_ROOT)/library.mk
