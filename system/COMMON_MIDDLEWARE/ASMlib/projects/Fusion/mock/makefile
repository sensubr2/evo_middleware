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
#  Version      :  
#  Type of file :  makefile
#  Description  :  Script to generate and compile the ASM mock
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
##############################################################################

# Editable things in this section - 
# See $(NDS_ROOT)/tools/nds/auto_mock/readme.txt for full details

# ASM is part of Media Services (Component is ms_asm_mock)

COMPONENT_PREFIX := ms
ORIG_COMPONENT_NAME := asm

include ../src/dependencies.mk
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/media_services/asm/mock/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers 

##############################################################################

include $(NDS_ROOT)/tools/nds/auto_mock/mock.mk



