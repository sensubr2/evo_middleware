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
#  Description  :  Project makefile for Fusion 2 VPHONE project.
##############################################################################

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

##################################################################
# Identifiers as used in the name given to the verifier
# Refer to document STA16620
##################################################################

ifeq "$(NDS_BUILD_ROOT)" ""
$(warning TBD: NDS_BUILD_ROOT required)
endif

ifeq "$(NDS_PLATFORM)" ""
$(warning TBD: NDS_PLATFORM required)
endif

ifeq "$(NDS_PROJECT)" ""
$(warning TBD: NDS_PROJECT required)
endif

NDS_TOOLS:=$(NDS_ROOT)/tools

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

# LOCAL_COMPONENTS := misc_libraries/avcu/test
# LOCAL_COMPONENTS += misc_libraries/avcu/src
PROJECT_DEFINES+=MSCQ175308
LOCAL_COMPONENTS := ../processes/avcu_process
LOCAL_COMPONENTS += ../processes/client_process
LOCAL_COMPONENTS += ../processes/mw_process


##################################################################
#
# Project-specific defines.
#
##################################################################

# Set Warnings as errors, unless it has already been defined
ifndef WARN_AS_ERR
export WARN_AS_ERR = YES
endif 

CPPUTEST_EXES=abr_wrapper_micro_test_tests \
			  avcu_cdm_statemachine_micro_test_tests \
			  avcu_cdm_server_micro_test_tests \
			  avcu_cdm_client_micro_test_tests \
			  avcu_cdm_server_ipc_micro_test_tests \
			  avcu_cdm_decrypter_micro_test_tests \
			  avcu_api_micro_test_tests \
			  avcu_cdm_api_micro_test_tests

epilogue::

	`echo "#!/bin/bash" >  $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin/avcu_script.sh`
	$(foreach var,$(CPPUTEST_EXES), echo "/NDS/bin/$(var)" >> $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin/avcu_script.sh;)
	`echo "/NDS/bin/mw_process" >> $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin/avcu_script.sh`
	`chmod 777 $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin/avcu_script.sh`
	`cd $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/config/ && $(NDS_BUILD_ROOT)/FusionConfig/FusionConfigImport CFG2BIN ./ *.cfg`
	
##################################################################
# Include the core fusion2 project functionlity.
##################################################################
include $(NDS_ROOT)/projects/fusion2/makefile
-include $(VOB_ROOT)/FUSIONOS/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/postlink.mk


##################################################################
# End of File.
##################################################################
