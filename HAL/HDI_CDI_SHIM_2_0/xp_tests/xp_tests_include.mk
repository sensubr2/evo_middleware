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
#  File Name    :  xp_tests_include.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling xp tests
#
##############################################################################
#-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

$(warning NOVA-WARNING:1:COMPONENT_INCLUDE_PATHS=$(COMPONENT_INCLUDE_PATHS))

-include $(COMPONENTS_DIR)/HDI_CDI_SHIM_2_0/HDI_CDI_SHIM_2_0_defines.mk
-include $(COMPONENTS_DIR)/HDI_CDI_SHIM_2_0/HDI_CDI_SHIM_2_0_include_paths.mk

# Include all mock path within shim and outside dependencies also


###################
# End of Makefile #
###################


