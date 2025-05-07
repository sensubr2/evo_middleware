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

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

$(warning Snehal:1:COMPONENT_INCLUDE_PATHS=$(COMPONENT_INCLUDE_PATHS))

-include $(COMPONENTS_DIR)/Graphics/graphics_defines.mk
-include $(COMPONENTS_DIR)/Graphics/graphics_include_paths.mk
$(warning Snehal:2:COMPONENT_INCLUDE_PATHS=$(COMPONENT_INCLUDE_PATHS))

# Include all mock path within AppEngine and outside dependencies also
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/xp_tests/mock
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/xp_tests/mock/cdi/blender/code
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/xp_tests/mock/davinci/code
 
###################
# End of Makefile #
###################


