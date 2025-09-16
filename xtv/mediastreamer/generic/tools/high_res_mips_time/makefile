#/******************************************************************************\
#  Copyright (C) 2003  : NDS Ltd.

#  P R O P R I E T A R Y        C O N F I D E N T I A L

#  The copyright of this document is vested in NDS Ltd. without whose prior
#  written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.

#  ===========================================================================
#  \Makefile for mediastreamer

#  ===========================================================================
#  VSS file:    $Workfile: $    $Revision: $
#  VSS last change:    $Author: $    $Date: $    $Modtime: $

#\******************************************************************************/

#
#include common definitions make file
#
include $(NDS_DIR)/makedefs.mk

#
# name of this component
#
COMPNAME := high_res_mips_time

#
# the output type for this component, which can take to values:
# lib - for staticlibrary
# toplib - static lib that archives other libraries
# bin - for binary executable
#
TYPE := lib

#
# sub-components that this component relies on, if such exist
# the components must be compiled before this one
#
DEPENDANT_COMPONENTS := 

# redefine or add variables received from the makefile that called us
# so that we could add more compiler flags needed specifically
# for this component
#
CPPFLAGS_common += 

CPPFLAGS_debug += 

#
# more strict warnings, should be ANSI C compliant
#
#TODO: either enclose this in an ifdef, or add it to makedefs.mk

#
# source files
#
SRCS := ms_profiler_port.c

#
# command for moving temp files into a temp directory
#
install:
	 $(MAKE) -f make_module.mk
	-$(MKDIR) $(NFSROOT_DIR)/$(SRC_DIR)
	-$(CP) $(addprefix $(SRC_DIR)/, $(SRCS)) $(NFSROOT_DIR)/$(SRC_DIR)

#
# remove the temp files
#
clean_install:
	-$(RM) temp/*
	-$(RMDIR) temp

#
# include common rules to make this component
#
include $(NDS_DIR)/makerules.mk

