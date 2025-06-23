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

#-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#$(warning NOVA-WARNING:1:COMPONENT_INCLUDE_PATHS=$(COMPONENT_INCLUDE_PATHS))

#-include $(COMPONENTS_DIR)/AppEngine/appengine_defines.mk
#-include $(COMPONENTS_DIR)/AppEngine/appengine_include_paths.mk



COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/AppEngine/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/GIRGIT_MANAGER/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/GIRGIT_MANAGER/inc/
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/../projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/projects/DBSPVR/dspab3/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/psclite/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/psclite/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/LPS/include/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/AppEngine/code/storage/include/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/sdbm/include/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/storage_util/include/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/casm/inc/

#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/AppEngine/code/mediaplayer/code/
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/AppEngine/code/mediaplayer/code/

# Include all mock path within AppEngine and outside dependencies also
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xp_tests/mock
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xp_tests/mock/mediaplayer/code

# Include all mock path within AppEngine and outside dependencies also
#COMPONENT_INCLUDE_PATHS:=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../xp_tests/mock
#COMPONENT_INCLUDE_PATHS:=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../xp_tests/mock/code
 
###################
# End of Makefile #
###################


