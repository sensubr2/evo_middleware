#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################


##############################################################################
# Input list of header files
##############################################################################
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/test/labrat/meta_lrt/export/optv_lrt.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc/xt_t448.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/export/meta_def.h
#GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/export/meta_pdl.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/export/meta_rpl.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/export/meta_srv.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/inc/meta_alm.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/test/labrat/meta_lrt/export/metaca_lrt.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/test/labrat/meta_lrt/export/cameta_lrt.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/test/labrat/meta_lrt/export/legacy_lrt.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/test/labrat/meta_lrt/export/meta_lrt.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/rhl/test/labrat/rasp_lrt/export/rasp_ldi_lrt.h
GENERATOR_INPUT_HEADERS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/rhl/test/labrat/rasp_lrt/export/rasp_lrt.h
##############################################################################



#####################################################################################
# Additional include paths required by the input list 
#####################################################################################
COMPONENT_INCLUDE_PATHS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/export/
COMPONENT_INCLUDE_PATHS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/test/labrat/meta_lrt/export/
COMPONENT_INCLUDE_PATHS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/mdi/inc/
COMPONENT_INCLUDE_PATHS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/rhl/test/labrat/rasp_lrt/export/
COMPONENT_INCLUDE_PATHS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/include
COMPONENT_INCLUDE_PATHS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/inc
COMPONENT_INCLUDE_PATHS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xosglue/posix/export
COMPONENT_INCLUDE_PATHS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/xosglue/posix/export
COMPONENT_INCLUDE_PATHS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/fs_fos/export
COMPONENT_INCLUDE_PATHS     += $(NDS_ROOT)/$(NDS_PLATFORM)/nds/xtvser/xdebug/export
#####################################################################################

#####################################################################################
# Additional include paths required by the input list 
#####################################################################################
INCLUDE_PATH_CDI := $(NDS_ROOT)/../../../FUSIONOS/BLD_NDS_INTEL_X86_WIN_STBS_01/platform_cfg/$(NDS_HOST)/inc/CDI_INC/include
INCLUDE_PATH_STD := $(NDS_ROOT)/../../../FUSIONOS/BLD_NDS_INTEL_X86_WIN_STBS_01/platform_cfg/$(NDS_HOST)/inc/CRT_Include
INCLUDE_PATH_NDS := $(NDS_ROOT)/../../../FUSIONOS/BLD_NDS_INTEL_X86_WIN_STBS_01/platform_cfg/$(NDS_HOST)/inc
#####################################################################################


#####################################################################################
# Defines the header files should compile with 
#####################################################################################
COMPONENT_CC_DEFINES += PUBLIC_API INTERNAL_API XDEBUG_LAB_COMPILE_LEVEL
#####################################################################################


#####################################################################################
# DO NOT EDIT BELOW THIS LINE !!!
#####################################################################################
COMPONENT_INCLUDE_PATHS += $(LABRAT_DIR)/src/inc
COMPONENT_INCLUDE_PATHS += $(LABRAT_CONFIG_DIR)/temp_tagged_headers
COMPONENT_INCLUDE_PATHS += $(sort $(dir $(GENERATOR_INPUT_HEADERS)))
#####################################################################################



###################
# End of makefile #
###################
