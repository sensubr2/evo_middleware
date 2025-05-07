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
#  Description  :  Script to compile ams component C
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
#  NDS_MAKE_ROOT                             Root directory
#
##############################################################################
-include $(NDS_MAKE_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
ifneq (,$(filter $(NDS_PROJECT),r15 d1x h2x lr15 l1x))
export PROJ_NAME=directv
export TOOLSET_NAME=$(NDS_PLATFORM)
export AMS_COMP_PATH=$(LIBRARIES_SRCDIR_ams)
export AMS_ROOT=$(LIBRARIES_SRCDIR_ams)
export NDS_BUILD_TYPE_ams=$(NDS_BUILD_TYPE)
-include $(NDS_MAKE_ROOT)/components/libname/ams_libname.mk
COMPONENT_LIBRARY_NAME:=$(LIB_NAME)
COMPONENT_NAME:=$(basename $(LIB_NAME))
COMPONENT_NAME:=$(LIB_NAME)
else
export AMS_COMP_PATH=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_ams)
export AMS_ROOT=$(LIBRARIES_SRCDIR_ams)
COMPONENT_NAME:=ams
endif


include $(AMS_COMP_PATH)/ams_libraries.mk
include $(AMS_COMP_PATH)/ams_build_definitions.mk
prologue: start_parser all cp_libs

ifndef BOXTYPE
ifeq ($(BOX_TYPE),zapper)
export BOXTYPE = dbox
endif
ifeq ($(BOX_TYPE),xtv)
export BOXTYPE = pvr
endif
endif

.PHONY: start_parser
start_parser:
	@echo "PROJ_NAME_4_AMS = $(PROJ_NAME_4_AMS)"
	@echo "CUSTOMER = $(CUSTOMER)"
	@echo "PROJ_NAME = $(PROJ_NAME)"
	@echo "DEFINE FXSNZ = $(FXSNT)"
	@echo "SSF_VERSION = $(SSF_VERSION)"
	@echo "AMS ROOT = $(AMS_ROOT)"
	@echo "BOX_TYPE = $(BOX_TYPE)"
	@echo "BOXTYPE = $(BOXTYPE)"
	@echo "COMPONENT_CC_DEFINES = $(COMPONENT_CC_DEFINES)"

.PHONY: cp_libs
cp_libs:
ifeq (,$(filter $(PROJ_NAME),mor directv))
	@echo "Copying $(COMPONENT_NAME) $(NDS_PLATFORM) libraries to $(NDS_PLATFORM) tree"
	@echo "from $(NDS_BUILD_ROOT)$(NDS_PLATFORM)/$(COMPONENT_NAME)/$(COMPONENT_NAME)$(PLATFORM_LIB_SUFFIX)"
	$(COMMANDS_MKDIR) $(AMS_COMP_PATH)/libs/$(SPECIAL_TYPE)
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)$(NDS_PLATFORM)/$(COMPONENT_NAME)$(FXSNT)/$(COMPONENT_NAME)$(PLATFORM_LIB_SUFFIX)" $(NDS_ROOT)/$(NDS_PLATFORM)/$(NDS)/$(COMPONENT_NAME)/libs/$(SPECIAL_TYPE)/$(COMPONENT_NAME)$(FXSNT)_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)
	$(COMMANDS_MKDIR) $(NDS_ROOT)/$(NDS_PLATFORM_TREE)/$(NDS)/$(COMPONENT_NAME)/LIBS/$(NDS_PROJECT)/$(BOXTYPE_VERSION)/$(NDS_PLATFORM)_$(TOOLSET_NAME)
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(COMPONENT_NAME)$(FXSNT)/$(COMPONENT_NAME)$(PLATFORM_LIB_SUFFIX)" $(NDS_ROOT)/$(NDS_PLATFORM_TREE)/$(NDS)/$(COMPONENT_NAME)/LIBS/$(NDS_PROJECT)/$(BOXTYPE_VERSION)/$(NDS_PLATFORM)_$(TOOLSET_NAME)/$(COMPONENT_NAME)$(FXSNT)_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)
endif

COMPONENT_CC_DEFINES :=AMS_BUILD

COMPONENT_INCLUDE_PATHS :=

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES :=



ifeq ($(NDS_PROJECT),r15)
export BOXTYPE=pvr
export BOXTYPE_VERSION=pvr
endif

ifeq ($(NDS_PROJECT),lr15)
export BOXTYPE=pvr
export BOXTYPE_VERSION=pvr
endif

ifeq ($(NDS_PROJECT),d1x)
export BOXTYPE=dbox
export BOXTYPE_VERSION=dbox
endif

ifeq ($(NDS_PROJECT),l1x)
export BOXTYPE=dbox
export BOXTYPE_VERSION=dbox
endif

ifeq ($(NDS_PROJECT),h2x)
export BOXTYPE=dbox
export BOXTYPE_VERSION=hbox
endif

##############################################################################
#									GENERIC		
##############################################################################
ifneq ($(PROJ_NAME_4_AMS),skyit)
COMPONENT_SOURCE_LIBRARIES += ams_config 
COMPONENT_SOURCE_LIBRARIES += ams_ssfmngr
endif
COMPONENT_SOURCE_LIBRARIES += ams_framework 
COMPONENT_SOURCE_LIBRARIES += ams_amsportinglayer
COMPONENT_SOURCE_LIBRARIES += ams_$(PROJ_NAME_4_AMS)

##############################################################################
#									PROJECT SPECIFIC		
##############################################################################

ifndef BOXTYPE
  $(warning Error, you must specify BOXTYPE:=<box type(pvr|dbox)>)
else
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES
COMPONENT_SOURCE_LIBRARIES += ams_$(PROJ_NAME_4_AMS)_$(BOXTYPE)
endif

ifeq ($(PROJ_NAME_4_AMS),directv)
COMPONENT_SOURCE_LIBRARIES += ams_live
COMPONENT_SOURCE_LIBRARIES += ams_iapp
COMPONENT_SOURCE_LIBRARIES += ams_signal
COMPONENT_SOURCE_LIBRARIES += ams_sysInfo
ifeq ($(BOXTYPE),pvr)
COMPONENT_SOURCE_LIBRARIES += ams_play
COMPONENT_SOURCE_LIBRARIES += ams_dvr
COMPONENT_SOURCE_LIBRARIES += ams_diagnostic
ifeq ($(NDS_PROJECT),r15)
COMPONENT_SOURCE_LIBRARIES += ams_xads
endif
endif
endif

ifeq ($(PROJ_NAME_4_AMS),dogan)
COMPONENT_SOURCE_LIBRARIES += ams_live
COMPONENT_SOURCE_LIBRARIES += ams_iapp
COMPONENT_SOURCE_LIBRARIES += ams_signal
endif


ifeq ($(PROJ_NAME_4_AMS),hot)
COMPONENT_SOURCE_LIBRARIES += ams_live
COMPONENT_SOURCE_LIBRARIES += ams_iapp
endif

ifeq ($(PROJ_NAME_4_AMS),yes)
COMPONENT_SOURCE_LIBRARIES += ams_live
COMPONENT_SOURCE_LIBRARIES += ams_iapp
COMPONENT_SOURCE_LIBRARIES += ams_signal
ifeq ($(BOXTYPE),pvr)
COMPONENT_SOURCE_LIBRARIES += ams_play
COMPONENT_SOURCE_LIBRARIES += ams_dvr
COMPONENT_SOURCE_LIBRARIES += ams_diagnostic
endif
endif

ifeq ($(PROJ_NAME),mor)
COMPONENT_SOURCE_LIBRARIES += ams_live
COMPONENT_SOURCE_LIBRARIES += ams_iapp
COMPONENT_SOURCE_LIBRARIES += ams_sysInfo

#ifneq ( ,$(findstring AMS_WITH_SIGNAL, $(COMPONENT_CC_DEFINES)))
    COMPONENT_SOURCE_LIBRARIES += ams_signal
#endif

ifeq ($(BOXTYPE),pvr)
COMPONENT_SOURCE_LIBRARIES += ams_play
COMPONENT_SOURCE_LIBRARIES += ams_dvr
COMPONENT_SOURCE_LIBRARIES += ams_diagnostic
#ifneq ( ,$(findstring XTVSER_FEATURE_XADS, $(COMPONENT_CC_DEFINES)))
COMPONENT_SOURCE_LIBRARIES += ams_xads
#endif
endif
endif

ifeq ($(PROJ_NAME_4_AMS),foxtel)
COMPONENT_SOURCE_LIBRARIES += ams_live
COMPONENT_SOURCE_LIBRARIES += ams_iapp
ifeq ($(BOXTYPE),pvr)
COMPONENT_SOURCE_LIBRARIES += ams_play
COMPONENT_SOURCE_LIBRARIES += ams_dvr
COMPONENT_SOURCE_LIBRARIES += ams_diagnostic
endif
endif

ifeq ($(PROJ_NAME_4_AMS),sky_nz)
COMPONENT_SOURCE_LIBRARIES += ams_live
COMPONENT_SOURCE_LIBRARIES += ams_iapp
ifeq ($(BOXTYPE),pvr)
COMPONENT_SOURCE_LIBRARIES += ams_play
COMPONENT_SOURCE_LIBRARIES += ams_dvr
COMPONENT_SOURCE_LIBRARIES += ams_diagnostic
endif
endif

ifeq ($(PROJ_NAME_4_AMS),skyit)
COMPONENT_SOURCE_LIBRARIES += ams_play
COMPONENT_SOURCE_LIBRARIES += ams_barb
endif


##############################################################################
#									FEATURES		
##############################################################################

ifdef AMS_PLAY
 COMPONENT_SOURCE_LIBRARIES += ams_play
endif
ifdef AMS_DVR
 COMPONENT_SOURCE_LIBRARIES += ams_dvr
endif
ifdef AMS_DIAGNOSTIC
 COMPONENT_SOURCE_LIBRARIES += ams_diagnostic
endif
ifdef AMS_SIGNAL
 COMPONENT_SOURCE_LIBRARIES += ams_signal
endif
ifdef AMS_PORTING_LAYER
 COMPONENT_SOURCE_LIBRARIES += ams_amsportinglayer
endif

include $(AMS_COMP_PATH)/ams_libraries.mk
include $(NDS_MAKE_ROOT)/library.mk
