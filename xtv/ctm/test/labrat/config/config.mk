#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################


COMPONENTS_DIR := ../../../../..

#####################################################################################
# Additional include paths required by the input list
#####################################################################################
include $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/ctm/ctm_ft_libraries.mk
COMPONENT_INCLUDE_PATHS +=  $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/ctm/test/labrat/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/include
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/platforms/nsnp/win32/inc/STBS_inc
#####################################################################################


##############################################################################
# Input list of header files
##############################################################################
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/ctm/export/ctm_common.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc/impexp.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/ctm/export/ctm_control.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/ctm/export/ctm_listener.h
#GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/ctm/Externals/include/FLM.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc/tdate.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/test/labrat/inc/opentv_http.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/ctm/FT/include/ms.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/ctm/FT/include/ms_pdl.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/ctm/test/labrat/inc/xtv_labrat_simulators_and_stubs.h
# GENERATOR_INPUT_HEADERS += O:/dkidron_ctm_ft_main/ti_drivers_vob/build_root_comp/NSNP/nds/xtvser/ctm/test/labrat/inc/xtv_labrat_simulators_and_stubs.h
##############################################################################

#####################################################################################
# Additional include paths required by the input list 
#####################################################################################
INCLUDE_PATH_CDI := $(NDS_ROOT)/../../FUSIONOS/BLD_NDS_INTEL_X86_WIN_STBS_01/platform_cfg/$(NDS_HOST)/inc/CDI_INC/include
INCLUDE_PATH_STD := $(NDS_ROOT)/../../FUSIONOS/BLD_NDS_INTEL_X86_WIN_STBS_01/platform_cfg/$(NDS_HOST)/inc/CRT_Include
INCLUDE_PATH_NDS := $(NDS_ROOT)/../../FUSIONOS/BLD_NDS_INTEL_X86_WIN_STBS_01/platform_cfg/$(NDS_HOST)/inc
#####################################################################################


#####################################################################################
# Defines the header files should compile with
#####################################################################################
COMPONENT_CC_DEFINES += XTVSER_CONFIG_PROJECT_SKY_PLUS
COMPONENT_CC_DEFINES += XTVSER_CONFIG_PLATFORM_PC
COMPONENT_CC_DEFINES += XTVSER_CONFIG_XTV_ROADMAP_6
COMPONENT_CC_DEFINES += XTVSER_CONFIG_PROJECT_PDL
COMPONENT_CC_DEFINES += XDEBUG_STANDALONE
COMPONENT_CC_DEFINES += XTVSER_CONFIG_PSC_ON XTVSER_CONFIG_CPU_TYPE="ST5528"
COMPONENT_CC_DEFINES += NEW_CTM_API


#####################################################################################
GENERATOR_INCLUDE_PATHS += -p

#####################################################################################
# DO NOT EDIT BELOW THIS LINE !!!
#####################################################################################
COMPONENT_INCLUDE_PATHS += $(LABRAT_DIR)/src/inc
COMPONENT_INCLUDE_PATHS += $(sort $(dir $(GENERATOR_INPUT_HEADERS)))
#####################################################################################

###################
# End of makefile #
###################
