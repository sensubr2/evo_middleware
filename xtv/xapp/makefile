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
#  Description  :  Script to compile xrpc_xapp_$(PROJ_NAME) component C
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
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
COMPONENTS_DIR := ../../..


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := xapp_pc

#*********************************************************
# Compiler defines for this component
#*********************************************************

epilogue: xapp_execute
ifeq ($(NDS_PROJECT),foxtel_iq2_2sr)
XAPP_PROJECT="XTV6 FOXTEL UDP"
endif
ifeq ($(NDS_PROJECT),foxtel_iq1_5)
XAPP_PROJECT="XTV6 FOXTEL UDP"
endif
ifeq ($(NDS_PROJECT),sky_nz)
XAPP_PROJECT="XTV6 FOXTEL UDP"
endif
ifeq ($(NDS_PROJECT),foxtel_iq2_4sr)
XAPP_PROJECT="XTV6 FOXTEL 4SR"
endif

ifeq ($(NDS_PROJECT),fxsnt_ams_ixtv)
ifeq ($(NDS_PLATFORM),fbop)
XAPP_PROJECT="XTV6 FOXTEL 4SR"
endif
ifeq ($(NDS_PLATFORM),fb2op)
XAPP_PROJECT="XTV6 FOXTEL UDP"
endif
ifeq ($(NDS_PLATFORM),fsop)
XAPP_PROJECT="XTV6 FOXTEL"
endif
endif

ifeq ($(NDS_PROJECT),fxsnt_shrek)
ifeq ($(NDS_PLATFORM),fbop)
XAPP_PROJECT="XTV6 FOXTEL 4SR"
endif
ifeq ($(NDS_PLATFORM),fb2op)
XAPP_PROJECT="XTV6 FOXTEL UDP"
endif
ifeq ($(NDS_PLATFORM),fsop)
XAPP_PROJECT="XTV6 FOXTEL"
endif
endif

ifeq ($(NDS_PROJECT),foxtel_epg2009)
ifeq ($(NDS_PLATFORM),fbop)
XAPP_PROJECT="XTV6 FOXTEL 4SR"
endif
ifeq ($(NDS_PLATFORM),fb2op)
XAPP_PROJECT="XTV6 FOXTEL UDP"
endif
ifeq ($(NDS_PLATFORM),fsop)
XAPP_PROJECT="XTV6 FOXTEL"
endif
endif


ifeq ($(NDS_PROJECT),foxtel_pvod)
XAPP_PROJECT="XTV6 FOXTEL"
endif

#if  NDS_PROJECT is skit_ams or skit_pvod
ifneq (,$(filter $(NDS_PROJECT),skit_ams skit_pvod)) 
ifeq ($(NDS_PLATFORM),isop)
XAPP_PROJECT="XTV6 SKIT"
endif
ifeq ($(NDS_PLATFORM),ibop)
XAPP_PROJECT="XTV6 SKIT UDP"
endif
ifeq ($(NDS_PLATFORM),ibop_sd)
XAPP_PROJECT="XTV6 SKIT UDP"
endif
ifeq ($(NDS_PLATFORM),ibos)
XAPP_PROJECT="XTV6 SKIT UDP"
endif
ifeq ($(NDS_PLATFORM),ibos4)
XAPP_PROJECT="XTV6 SKIT UDP"
endif
endif
ifeq ($(NDS_PROJECT),orchid)
XAPP_PROJECT="XTV6"
endif
ifeq ($(NDS_PROJECT),mor)
XAPP_PROJECT="XTV6 MOR"
endif
.PHONY: xapp_execute
COMPONENT_CC_DEFINES :=
COMPONENT_CC_DEFINES_DEBUG:=

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES +=$(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(PROJ_NAME),mor)
SLN_PATH:=$(NDS_ROOT)/components/$(XTV_PATH)/xtvser/test_tools/xapp
else
SLN_PATH:=$(NDS_ROOT)/$(NDS_PLATFORM)/$(NDS)/$(XTV_PATH)/xtvser/test_tools/xapp
endif
ifdef TestTools
xapp_execute:
ifeq ($(pc_side), yes)
	@echo ++++++Execute xapp xapp_plus.sln for "$(XAPP_PROJECT)" project
	$(WINDIR)/Microsoft.NET/Framework/v2.0.50727/msbuild.exe $(SLN_PATH)/xapp_plus.sln /v:m /t:Rebuild /p:Configuration=$(XAPP_PROJECT)  /p:DefineConstants="$(COMPONENT_CC_DEFINES)"
endif
endif



#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS :=

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


