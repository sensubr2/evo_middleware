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

#COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(COMPONENTS_DIR)/casm/casm_defines.mk
include $(COMPONENTS_DIR)/casm/casm_include_paths.mk

# Casm code includes
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)/../core/code/

# Include all mock path within AppEngine and outside dependencies also
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)/../xp_tests/mock
#COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)/../xp_tests/mock/code

###################
# End of Makefile #
###################
