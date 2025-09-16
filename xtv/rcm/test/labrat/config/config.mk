#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################


#####################################################################################
# Additional include paths required by the input list 
#####################################################################################
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/include
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/platforms/nsnp/win32/inc/STBS_inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/rcm/framework/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/rcm/framework/rcm_utils/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/rcm/plugins_repository/generic/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/xdebug/export

#####################################################################################


##############################################################################
# Input list of header files
##############################################################################
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc/x37_xdevman.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc/x37_gen.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc/x37_psched.h
#GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc/dafna.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc/rcm.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc/tv_core.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc/tdate.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/rcm/test/labrat/inc/xtvser_used_by_rcm.h
##############################################################################


#####################################################################################
# Additional include paths required by the input list 
#####################################################################################
INCLUDE_PATH_CDI := $(NDS_ROOT)/../../FUSIONOS/BLD_NDS_INTEL_X86_WIN_STBS_01/platform_cfg/$(NDS_HOST)/inc/CDI_INC/include
INCLUDE_PATH_STD := $(NDS_ROOT)/../../FUSIONOS/BLD_NDS_INTEL_X86_WIN_STBS_01/platform_cfg/$(NDS_HOST)/inc/CRT_Include
INCLUDE_PATH_NDS := $(NDS_ROOT)/../../FUSIONOS/BLD_NDS_INTEL_X86_WIN_STBS_01/platform_cfg/$(NDS_HOST)/inc
#####################################################################################
#MY_DEFINES = RCM_TEST_ENV XTVSER_CONFIG_PLATFORM_PC XTVSER_CONFIG_DTV1  
#MY_DEFINES += XTVSER_CONFIG_PSC_ON XTVSER_CONFIG_PROJECT_DIRECTV XTVSER_CONFIG_XPUSH_ON 
#MY_DEFINES += XTVSER_CONFIG_SUPPRESS_ON XTVSER_CONFIG_XTV_ROADMAP_5 NO_SUPPORT_FOR_POST_MORTEM_BUFFER 
#MY_DEFINES += NO_SSP_XDEBUG_SUPPORT XDEBUG_LAB_COMPILE_LEVEL XPUSH_CONFIG_DEBUG_ON 
#MY_DEFINES += RCM_PATCHES XTVSER_CONFIG_CPU_TYPE="ST5528" 

#COMPONENT_CC_DEFINES += $(MY_DEFINES) 


#####################################################################################
# Defines the header files should compile with 
#####################################################################################
# MY_DEFINES = RCM_TEST_ENV XTVSER_CONFIG_PLATFORM_PC XTVSER_CONFIG_DTV1  
# MY_DEFINES += XTVSER_CONFIG_PSC_ON XTVSER_CONFIG_PROJECT_DIRECTV XTVSER_CONFIG_XPUSH_ON 
# MY_DEFINES += XTVSER_CONFIG_SUPPRESS_ON XTVSER_CONFIG_XTV_ROADMAP_5 NO_SUPPORT_FOR_POST_MORTEM_BUFFER 
# MY_DEFINES += NO_SSP_XDEBUG_SUPPORT XDEBUG_LAB_COMPILE_LEVEL XPUSH_CONFIG_DEBUG_ON 
# MY_DEFINES += RCM_PATCHES XTVSER_CONFIG_CPU_TYPE="ST5528" 
MY_DEFINES = XTVSER_CONFIG_PROJECT_SKY_PLUS XTVSER_CONFIG_PLATFORM_PC XTVSER_CONFIG_XTV_ROADMAP_5 
COMPONENT_CC_DEFINES += $(MY_DEFINES) 



#####################################################################################
$ GENERATOR_INCLUDE_PATHS += -p

#####################################################################################
# DO NOT EDIT BELOW THIS LINE !!!
#####################################################################################
COMPONENT_INCLUDE_PATHS += $(LABRAT_DIR)/src/inc
COMPONENT_INCLUDE_PATHS += $(sort $(dir $(GENERATOR_INPUT_HEADERS)))
#####################################################################################


###################
# End of makefile #
###################
