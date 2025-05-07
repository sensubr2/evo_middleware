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
#  File Name    :  Makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to build MHSI library
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_ROOT                             Root directory
#
##############################################################################

##############################################################################
# Environment Variable
##############################################################################

## Set the root directory and export it to all make file.

export NDS_ROOT:=$(shell PWD)

##############################################################################

##########################################################
##		Component include path and build options    	 #
##########################################################

include build.mk

##########################################################
##		Local Variables for internal purpose   			 #
##########################################################

## This pattern is used to filter the .o files
PARTTERN := *.o

COMPONENT_NAME := mhsi

LIB_NAME := $(addsuffix .a, $(addprefix $(PREFIX_LIB),$(COMPONENT_NAME)))

EXE_NAME := appmhsi.exe

MHSI_COMPONENT_OBJS := $(OBJS_CMCF)/$(PARTTERN)
MHSI_COMPONENT_OBJS += $(OBJS_MHC)/$(PARTTERN)
MHSI_COMPONENT_OBJS += $(OBJS_BINXML)/$(PARTTERN)
MHSI_COMPONENT_OBJS += $(OBJS_MHSI)/$(PARTTERN)
MHSI_COMPONENT_OBJS += $(OBJS_PLATFORM_HEADER)/$(PARTTERN)
MHSI_COMPONENT_OBJS += $(COMPONENT_API_OBJS)/$(PARTTERN)

TEST_APP_OBJS := $(OBJS_TESTAPP)/$(PARTTERN)
MOCK_EXE_OBJS := $(OBJS_MOCK)/$(PARTTERN)

SMIT_OBJS := $(COMPONENT_SMIT_PORTING_OBJS)/$(PARTTERN) $(COMPONENT_SMIT_CABLIB_OBJS)/$(PARTTERN)

.PHONEY : clean lib

define create_exe_file
	$(CC_FLAG) -L. $(TOOLS_ROOT)/lib $(SMIT_OBJS) -o $(addprefix TestApp,$(EXE_NAME)) -l$(COMPONENT_NAME)
endef

define create_objects_to_source_files
	$(MAKE) -C $(PLATFORM_HEADER_ROOT)
	$(MAKE) -C $(CMCF_ROOT_FOLDER)
	$(MAKE) -C $(MHC_ROOT_FOLDER)
	$(MAKE) -C $(BINXML_ROOT_FOLDER)
	$(MAKE) -C $(MHSI_ROOT_FOLDER)
	$(MAKE) -C $(COMPONENT_API_ROOT)
	$(CC_AR_FLAG) rc $(LIB_NAME) $(MHSI_COMPONENT_OBJS)
endef

exe:
	$(create_exe_file)

testapp:
	$(MAKE) -C $(MHSI_TESTAPP_ROOT)
	$(CC_FLAG) -L. $(TEST_APP_OBJS) -o $(OBJ_DIR)/$(addprefix TestApp,$(EXE_NAME)) -l$(COMPONENT_NAME)

lib:
	$(create_objects_to_source_files)

clean:
	$(MAKE) -C $(PLATFORM_HEADER_ROOT) clean
	$(MAKE) -C $(CMCF_ROOT_FOLDER) clean
	$(MAKE) -C $(MHC_ROOT_FOLDER) clean
	$(MAKE) -C $(BINXML_ROOT_FOLDER) clean
	$(MAKE) -C $(MHSI_ROOT_FOLDER) clean
	$(MAKE) -C $(OBJS_MOCK_ROOT) clean
	$(MAKE) -C $(MHSI_TESTAPP_ROOT) clean
	$(MAKE) -C $(COMPONENT_API_ROOT) clean
	rm -rf $(MHSI_INC_FOLDER_QC_SRC)/*.o
	rm -rf $(MHSI_INC_FOLDER_CC_SRC)/*.o
	rm -rf $(MHSI_INC_FOLDER_QC_SRC_MOCK)/*.o
	rm -f *.o *.a $(OBJ_DIR)/*.exe
	rm -rf $(LIB_NAME)
	rm -rf $(BINXML_JAR_LIB)/EwBaseDecoder.a
	rm -rf $(BINXML_JAR_LIB)/EwBaseDecoder-robust.a

###################
# End of makefile #
###################

