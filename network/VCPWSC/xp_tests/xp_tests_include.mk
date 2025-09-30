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

#*********************************************************
# Include paths for this component
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

$(warning NOVA-WARNING:1:COMPONENT_INCLUDE_PATHS=$(COMPONENT_INCLUDE_PATHS))

-include $(COMPONENTS_DIR)/VCPWSC/vcpwsc_defines.mk
-include $(COMPONENTS_DIR)/VCPWSC/vcpwsc_include_paths.mk

#****************************************************

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/VCPWSC/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/xp_tests/mock




###################
# End of Makefile #
###################
