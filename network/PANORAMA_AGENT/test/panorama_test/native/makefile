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
#  Description  :  
##############################################################################

COMPONENT_NAME:=panorama_test_native
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

include $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server/gen/common_defs.mk

COMPONENT_C_FILES:=native_rpc.c

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/common
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/common/xmlrpc/xmlrpc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/common/xmlrpc/libxml2/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server/mha

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
