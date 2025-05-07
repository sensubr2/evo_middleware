#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Type of file :  makefile
#  Description  :  Project makefile for the Fusion 2 mhsi project.
##############################################################################

##################################################################
# PROJECT_PREBUILT_LIBRARIES
##################################################################

PROJECT_PREBUILT_LIBRARIES:=

##################################################################
# List components which are built using the normal method,
# others are handled using an explicit rule.
# Each of the following components should have a makefile in
# .../components/$(LOCAL_COMPONENT)
##################################################################

ifeq ($(NDS_HOST), win32)

endif

LOCAL_COMPONENTS+=../processes/mhsi_test_process

##################################################################
# Set the NDS_CODE_ORIGIN variable for MISRA deviations
##################################################################

NDS_CODE_ORIGIN:=IN

##################################################################
# Project-specific defines.
# Note use of += so we don't overwrite component level project defines.
##################################################################

# Set definitions
#PROJECT_DEFINES+=SEARCH_LWG

# Set project definitions

#PROJECT_DEFINES+=SYSTEMUTIL_DEADLOCK_DEBUG_EXT
#PROJECT_DEFINES+=MEMMAN_EXTENDED_CHECK		# Perform additional checks, such as block validity

# Set IPC definitions
PROJECT_DEFINES+=IPC_ENABLE_FIFO

# Configure SYSTEMUTIL to display stack usage
PROJECT_DEFINES+=SYSTEMUTIL_THR_VERBOSE

# Allow STM_ST20_OS20_GNS_01 platform to use network
ifeq ($(filter-out  SAM_STM_ST20_OS20_GNS_01 PHI_STM_ST20_OS20_GNS_01, $(NDS_PLATFORM)),)
PROJECT_DEFINES+=NETWORK_4_STM_ST20_PLATFORM
endif

# Set user specific definitions
PROJECT_DEFINES+=$(USER_DEFINES)

##
# We're compiling in "test" mode
##
#PROJECT_DEFINES += MHSI_TEST_MODE

#PROJECT_DEFINES+=MHSI_CUNIT_TEST
PROJECT_MAKE_ARGS:=MHSI_CUNIT_TEST=YES

##################################################################
#
# Project-specific defines.
#
##################################################################

ifeq ($(NDS_PLATFORM),NDS_INTEL_X86_WIN_STBS_01)
	CONFIG_FILES_DIR:=win
endif

ifeq ($(filter-out  SAM_STM_ST20_OS20_GNS_01 PHI_STM_ST20_OS20_GNS_01, $(NDS_PLATFORM)),)
	CONFIG_FILES_DIR:=st
endif

ifeq ($(NDS_PLATFORM),SAM_BCM_MIPS4K_LNUX_DARWIN_01)
	CONFIG_FILES_DIR:=brcm
endif

##################################################################
# Include the core fusion2 project functionality.
##################################################################

-include $(NDS_ROOT)/projects/fusion2/makefile
-include $(VOB_ROOT)/FUSIONOS/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/postlink.mk

##################################################################
# Epilogue
# Copy the fs/NDS files:
##################################################################

LOCAL_NDS_FILES:=$(wildcard $(NDS_ROOT)/projects/$(NDS_PROJECT)/fs/NDS/*)


# Only run the copy if there are some files named like *.* in <project>/fs/NDS/
# - otherwise cp reports a spurious error.
##.PHONY:prologue epilogue

##prologue::
##	@echo "Executing $(PROJECT_NAME) specific prologue."


##################################################################
# Generate data files from MHSI_MASTER_CONFIG.XML
##################################################################

include $(NDS_ROOT)/projects/common/config_files.mk

##################################################################
# Epilogue
##################################################################

include $(NDS_ROOT)/projects/common/epilogue.mk

#.PHONY:prologue epilogue

prologue::
	@echo "Executing $(PROJECT_NAME) specific prologue."

epilogue::
	@echo "Executing $(PROJECT_NAME) specific epilogue."
	$(COMMANDS_CP) -rbu $(NDS_ROOT)/projects/$(NDS_PROJECT)/fs/NDS $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs
	@touch $@

##################################################################
# End of File.
##################################################################
