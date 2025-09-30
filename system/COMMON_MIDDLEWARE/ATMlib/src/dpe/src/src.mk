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
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################

DPE_COMPONENT_C_FILES := dpe_main.cpp
DPE_COMPONENT_C_FILES += dpe_manager.cpp
DPE_COMPONENT_C_FILES += ev_stack.cpp evaluator.cpp
DPE_COMPONENT_C_FILES += pam_manager.cpp
DPE_COMPONENT_C_FILES += attribute.cpp he_attribute_table.cpp
DPE_COMPONENT_C_FILES += ca_attribute.cpp ca_attribute_table.cpp
DPE_COMPONENT_C_FILES += attribute_table.cpp
DPE_COMPONENT_C_FILES += target_profile_table.cpp
DPE_COMPONENT_C_FILES += profile_holder.cpp
DPE_COMPONENT_C_FILES += tpm_parser.cpp
#DPE_COMPONENT_C_FILES += dpe_mhc_loader.cpp

## For test support ##
ifneq (,$(findstring XTVSER_FEATURE_DPE_TEST_SUPPORT,$(PROJECT_DEFINES)))
DPE_COMPONENT_C_FILES += ../test/test_support/dpe_test_support.cpp  
endif		 

ifneq (,$(findstring XTVSER_CONFIG_PROJECT_DIRECTV,$(PROJECT_DEFINES)))
	COMPONENT_C_FILES := DTV/dp.c
	ifeq ($(DTV_USE_DPE_STUBS),yes)
		COMPONENT_C_FILES += DTV/dpe_stubs.c
	endif
else
	COMPONENT_C_FILES := $(DPE_COMPONENT_C_FILES)
	
	#ifneq (,$(filter $(NDS_BUILD_TYPE),debug debug_fld))
	#COMPONENT_C_FILES += dpe_benchmark.cpp
	#endif	
endif

COMPONENT_EXCLUDE_LINT_C_FILES := $(DPE_COMPONENT_C_FILES)

###################
# End of Makefile #
###################
