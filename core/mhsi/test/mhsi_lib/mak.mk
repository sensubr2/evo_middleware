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
#  File Name    :  mak.mk
#  Version      :
#  Author       :  Kannan Vellaiah
#  Type of file :  makefile
#  Description  :  Makefile to build the object file from the given .c source file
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

##################################################################
##			Added the suffix and prefix of library name			 #
##################################################################

LIB_NAME := $(addsuffix .a, $(addprefix $(PREFIX_LIB),$(COMPONENT_NAME)))

##################################################################
##			 Extract the .c file and add the suffix 			 #
##################################################################

LOBJS := $(notdir $(patsubst %.c,%.o,$(COMPONENT_C_FILES)))
OBJS_ABSOLUTE_PATH := $(patsubst %.c,%.o,$(COMPONENT_C_FILES))

$(COMPONENT_NAME):	$(patsubst %.c,%.o,$(COMPONENT_C_FILES))
	$(MAK_DIR) -p $(OBJ_DIR)
	$(MAK_CP) -f $(OBJS_ABSOLUTE_PATH) $(OBJ_DIR)
	$(CC_AR_FLAG) rc $(LIB_NAME) $(addprefix $(OBJ_DIR)/,$(LOBJS))

$(patsubst %.c,%.o,$(COMPONENT_C_FILES)):	$(COMPONENT_C_FILES)
	$(CC_FLAG) $(addprefix -D,$(COMPONENT_CC_DEFINES)) \
	$(addprefix -I,$(COMPONENT_INCLUDE_PATHS) $(TOOLSET_INCLUDE)) $(C_OPTION) -c $(patsubst %.o,%.c,$@) -o $@

clean :
	rm -rf *.o *.a $(OBJ_DIR) $(OBJS_ABSOLUTE_PATH) $(DYNAMIC_HEADER_FILE) $(COMPONENT_OBJS_FILE)
###################
# End of makefile #
###################

