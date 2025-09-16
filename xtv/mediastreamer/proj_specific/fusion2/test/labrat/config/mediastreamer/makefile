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
#  Description  :  Script to compile section_filter_manager client component C
#                  sources
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  CINT_TMP_DEFS                        Defines needed for compilation of LabRat 
#                                       generated code.  
#  COMPONENTS_DIR                       Root of the components dir
#  NDS_PLATFORM_DIR                     The platform directory
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_ROOT                             Root directory
#  NDS_HOST                             Host used
#  LRT_DIR                              LabRat root directory
#
##############################################################################

COMPONENTS_DIR := ../../../../..
#NDS_PLATFORM_DIR := $(NDS_ROOT)/platforms/$(NDS_PLATFORM)
#include $(VOB_ROOT)/FUSIONOS/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/platform.mk
#ifeq ($(NDS_PLATFORM), SAM_BCM_MIPS4K_LNUX_DARWIN_01)
#LOCAL_PLATFORM_INCLUDE_PATHS+=$(VOB_ROOT)/SYSTEM_BIN/mips4k_gcc_x86_win32_01/mipsel-linux-uclibc/include
#endif

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

include $(LRT_DIR)/src/gen/makecint/config.mk

CINT_TMP_DEFS:= -DSUPPORT_CUNIT_MOCKS

#include $(NDS_ROOT)/library.mk


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************
#CINT_TMP_DEFS:= -DSUPPORT_CUNIT_MOCKS



#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

#include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


