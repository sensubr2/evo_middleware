#############################################################################
#  Copyright (c) 2002  : NDS Ltd.
#
#  P R O P R I E T A R Y        C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
#############################################################################
#
# Description: GNU makefile for fat for Pace_ST5514_OpenTv box
#
# Last change: $Author: Szak $ $Date: 8/04/04 17:46 $
#
#############################################################################

# export all variables for use in sub-makes
.EXPORT_ALL_VARIABLES:

# lib to build
LIB_NAME_PREFIX = KernelPortingLayer

# define different CCFLAGS for debug or nondebug builds
#CCFLAGS_SUBPROJ =  -DXPORT_DEBUG \
 
# list of objects for the lib
OBJ_LIST = \
        $(OBJ_DIR)/KernelPortingLayer_$(BUILD_TYPE).$(OBJ_EXT)


#		$(OBJ_DIR)/kthread_$(BUILD_TYPE).$(OBJ_EXT)  \

# targets
.PHONY: all
all :
	$(MAKE) -f ../xtvfs_lib.make $(SUBTARGET)

