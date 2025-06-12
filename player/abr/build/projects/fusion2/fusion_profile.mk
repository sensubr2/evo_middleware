#############################################################################
#  Copyright (c) 2007  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  fusion_profile.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the generic fusion2 makefile.
#
#                  In the makefile for a process or library, the required
#                  'FFF' to build with their associated defines 
#                  are identified by the variable 'PROFILE_FFF'.
#
# RULE:
# 
#
##############################################################################
#
#  Modification History
#  --------------------
#  # $Revision: 1.0 $$Author: pthomas $$Date: 2008/12/26 15:47:29 $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  FUSION_PROFILE_OPTIONS:				List of FFF for the profile used for the build
#  <FFF>_SETTINGS:						List of specific settings for each FFF used
#	
#  Symbols exported from this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  FUSION_PROFILE_DEFINES:              Profile defines for Fusion builds
#  FUSION_PROFILE_MAKE_ARGS:			
#                                       
##############################################################################


##################################################################
#
# Get the exact set of FFF and <FFF>_SETTINGS for a Project:
# BASE_PROFILE = FFF + <FFF>_SETTINGS
# PROJECT = BASE_PROFILE + CUSTOMISATION -optional_FFF -FFF_optional_SETTINGS
# 
##################################################################

# In case of a component product/mw project, include the NDS_MW_PROJECT
# it depends on.
ifeq (YES, $(PROJECT_USE_PRIVATE_MW_PROJECT))
  ifeq (,$(PROJECT_USE_MW_PROJECT))
    $(error ERROR: a component product/mw project SHALL be based on an official product/mw project or base profile)
  else
    ifneq (,$(wildcard $(NDS_ROOT)/projects/fusion2/profiling/mw_projects/$(PROJECT_USE_MW_PROJECT).mk))
      include $(NDS_ROOT)/projects/fusion2/profiling/mw_projects/$(PROJECT_USE_MW_PROJECT).mk
      LOCAL_PROJECT_USE_MW_PROJECT=$(NDS_ROOT)/projects/fusion2/profiling/mw_projects/$(PROJECT_USE_MW_PROJECT).mk
    else
      ifneq (,$(wildcard $(NDS_ROOT)/projects/fusion2/profiling/product_projects/$(PROJECT_USE_MW_PROJECT).mk))
        include $(NDS_ROOT)/projects/fusion2/profiling/product_projects/$(PROJECT_USE_MW_PROJECT).mk
        LOCAL_PROJECT_USE_MW_PROJECT=$(NDS_ROOT)/projects/fusion2/profiling/product_projects/$(PROJECT_USE_MW_PROJECT).mk
      else
        ifneq (,$(wildcard $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/$(PROJECT_USE_MW_PROJECT).mk))
          $(error ERROR: a component product/mw project SHALL be based on an official product/mw project, NOT on a base profile)
        else
          LOCAL_MSG := $(PROJECT_USE_MW_PROJECT).mk does not exist either in $(NDS_ROOT)/project/fusion2/profiling/*
          LOCAL_MSG += Please, check your PROJECT_USE_MW_PROJECT name
          $(error ERROR: $(LOCAL_MSG))
        endif
      endif 
    endif 
  endif
  # Check if the build is running in CI
  ifneq (,$(wildcard $(NDS_ROOT)/projects/fusion2/ci_flag.mk))
    include $(NDS_ROOT)/projects/fusion2/ci_flag.mk
    #LOCAL_MSG := Running in CI environment...
    #$(warning WARNING: $(LOCAL_MSG))
    CI_ENV := YES
  endif
endif

# Product projects remove optional FFF or FFF_SETTINGS from base profiles,
# Middleware projects add optional FFF or FFF_SETTINGS from base profiles,

LOCAL_PROFILE_REMOVE := $(FUSION_PROFILE_OPTIONS_REMOVE)
LOCAL_PROFILE_REMOVE += $(DEFAULT_SETTINGS_REMOVE)

ifeq ($(PROFILE_TYPE), mw_project)
  ifneq ($(strip $(LOCAL_PROFILE_REMOVE)),)
    $(error Middleware Projects shall only add optional FFF or settings, not remove them:$(LOCAL_PROFILE_REMOVE) )
  endif
  FUSION_PROFILE_OPTIONS += $(filter $(FUSION_PROFILE_OPTIONS_ADD), $(FUSION_PROFILE_OPT_OPTIONS))
  $(foreach fff, $(FUSION_PROFILE_OPTIONS), $(eval $(fff)_SETTINGS += $(filter $($(fff)_SETTINGS_ADD), $($(fff)_OPT_SETTINGS))))
else
  FUSION_PROFILE_OPTIONS += $(filter-out $(FUSION_PROFILE_OPTIONS_REMOVE), $(FUSION_PROFILE_OPT_OPTIONS))
  $(foreach fff, $(FUSION_PROFILE_OPTIONS), $(eval $(fff)_SETTINGS += $(filter-out $($(fff)_SETTINGS_REMOVE), $($(fff)_OPT_SETTINGS))))
endif

ifneq (,$(BASE_CUSTOMISATION_OPTIONS))
  LOCAL_CUSTOMISATION_OPTIONS := $(filter $(CUSTOMISATION_OPTIONS), $(BASE_CUSTOMISATION_OPTIONS))
else
  LOCAL_CUSTOMISATION_OPTIONS := $(CUSTOMISATION_OPTIONS)
endif

# Take component specific product/mw project into account
ifeq (YES, $(PROJECT_USE_PRIVATE_MW_PROJECT))

  # Get the original set of defines to dispay the difference afterwards
  LOCAL_ORIG_FUSION_PROFILE_DEFINES := $(foreach fff, $(FUSION_PROFILE_OPTIONS), FUSION_$(fff)_SUPPORTED)
  LOCAL_ORIG_FUSION_PROFILE_DEFINES += $(foreach fff, $(FUSION_PROFILE_OPTIONS), $(foreach fff_settings, $($(fff)_SETTINGS), $(fff)_$(fff_settings)))
  LOCAL_ORIG_FUSION_PROFILE_DEFINES := $(patsubst DEFAULT_%,%,$(LOCAL_ORIG_FUSION_PROFILE_DEFINES))
  LOCAL_ORIG_FUSION_PROFILE_DEFINES := $(filter-out FUSION_DEFAULT_SUPPORTED, $(LOCAL_ORIG_FUSION_PROFILE_DEFINES))
  LOCAL_ORIG_FUSION_PROFILE_DEFINES += $(LOCAL_CUSTOMISATION_OPTIONS)
  LOCAL_ORIG_FUSION_PROFILE_DEFINES := $(sort $(LOCAL_ORIG_FUSION_PROFILE_DEFINES))

  ifeq (YES,$(CI_ENV))
    ifneq (,$(FFF_DISABLE))
        $(call warn_level,Private Middleware Projects IN CI shall only add optional FFF or setting; not remove them: FFF_DISABLE= $(FFF_DISABLE))
    endif
    FFF_SETTINGS_DISABLE:=
    $(foreach fff, $(FUSION_PROFILE_OPT_OPTIONS),$(eval FFF_SETTINGS_DISABLE+= $(filter $($(fff)_SETTINGS_DISABLE), $($(fff)_OPT_SETTINGS))))
    FFF_SETTINGS_DISABLE:=$(strip $(FFF_SETTINGS_DISABLE))
    ifneq (,$(FFF_SETTINGS_DISABLE))
        $(call warn_level,Private Middleware Projects IN CI shall only add optional FFF or setting; not remove them: <fff>_SETTINGS_DISABLE= $(FFF_SETTINGS_DISABLE))
    endif
    ifneq (,$(CUSTOMISATION_OPTIONS_DISABLE))
        $(call warn_level,Private Middleware Projects IN CI shall only add optional FFF or setting; not remove them: CUSTOMISATION_OPTIONS_DISABLE= $(CUSTOMISATION_OPTIONS_DISABLE))
    endif
    LOCAL_ALL_FUSION_PROFILE_DEFINES:=
  else
    # Allow to add defines from all_defines.mk if this is private mw projects which are not running in CI
    INCLUDE_ALL_FUSION_PROFILE_DEFINES:=YES
    include $(NDS_ROOT)/projects/fusion2/profiling/base_profiles/all_defines.mk
    LOCAL_ALL_FUSION_PROFILE_OPTIONS := $(ALL_FUSION_PROFILE_OPTIONS)
    LOCAL_ALL_FUSION_PROFILE_OPTIONS += $(ALL_FUSION_PROFILE_OPT_OPTIONS)
    
    LOCAL_ALL_FUSION_PROFILE_OPTIONS := $(filter $(FFF_ENABLE), $(LOCAL_ALL_FUSION_PROFILE_OPTIONS))
    $(foreach fff, $(LOCAL_ALL_FUSION_PROFILE_OPTIONS), $(eval $(fff)_SETTINGS_ALL += $(filter $($(fff)_SETTINGS_ENABLE), $($(fff)_ALL_SETTINGS))))

    LOCAL_ALL_FUSION_PROFILE_DEFINES := $(foreach fff, $(LOCAL_ALL_FUSION_PROFILE_OPTIONS), FUSION_$(fff)_SUPPORTED)
    LOCAL_ALL_FUSION_PROFILE_DEFINES += $(foreach fff, $(LOCAL_ALL_FUSION_PROFILE_OPTIONS), $(foreach fff_settings, $($(fff)_SETTINGS_ALL), $(fff)_$(fff_settings)))

    LOCAL_ALL_FUSION_PROFILE_DEFINES += $(filter $(CUSTOMISATION_OPTIONS_ENABLE), $(ALL_CUSTOMISATION_OPTIONS))
  endif
  
  # Enable and Disable FFF/<FFF>_SETTINGS and CUSTOMISATION_OPTIONS as stated in the component NDS_MW_PROJECT
  FUSION_PROFILE_OPTIONS += $(filter $(FFF_ENABLE), $(FUSION_PROFILE_OPT_OPTIONS))
  FUSION_PROFILE_OPTIONS := $(filter-out $(filter $(FFF_DISABLE), $(FUSION_PROFILE_OPT_OPTIONS)), $(FUSION_PROFILE_OPTIONS))
  
  $(foreach fff, $(FUSION_PROFILE_OPTIONS), $(eval $(fff)_SETTINGS += $(filter $($(fff)_SETTINGS_ENABLE), $($(fff)_OPT_SETTINGS))))
  $(foreach fff, $(FUSION_PROFILE_OPTIONS), $(eval $(fff)_SETTINGS := $(filter-out $(filter $($(fff)_SETTINGS_DISABLE), $($(fff)_OPT_SETTINGS)), $($(fff)_SETTINGS))))
  
  ifneq (,$(BASE_CUSTOMISATION_OPTIONS))
    LOCAL_CUSTOMISATION_OPTIONS += $(filter $(CUSTOMISATION_OPTIONS_ENABLE), $(BASE_CUSTOMISATION_OPTIONS))
    LOCAL_CUSTOMISATION_OPTIONS := $(filter-out $(filter $(CUSTOMISATION_OPTIONS_DISABLE), $(BASE_CUSTOMISATION_OPTIONS)), $(LOCAL_CUSTOMISATION_OPTIONS))
  else
    LOCAL_CUSTOMISATION_OPTIONS += $(CUSTOMISATION_OPTIONS_ENABLE)
    LOCAL_CUSTOMISATION_OPTIONS := $(filter-out $(CUSTOMISATION_OPTIONS_DISABLE), $(LOCAL_CUSTOMISATION_OPTIONS))
  endif
endif

##################################################################
#
# Set FUSION_PROFILE_DEFINES that depend on the different FFF
# and FFF settings
#
##################################################################

FUSION_PROFILE_DEFINES := $(foreach fff, $(FUSION_PROFILE_OPTIONS), FUSION_$(fff)_SUPPORTED)
FUSION_PROFILE_DEFINES += $(foreach fff, $(FUSION_PROFILE_OPTIONS), $(foreach fff_settings, $($(fff)_SETTINGS), $(fff)_$(fff_settings)))

FUSION_PROFILE_DEFINES += $(LOCAL_ALL_FUSION_PROFILE_DEFINES)

# The DEFAULT FFF is an exception:
# it is not associated to a FUSION_DEFAULT_SUPPORTED define
# and its associated SETTINGS should not contain DEFAULT as prefix
FUSION_PROFILE_DEFINES := $(patsubst DEFAULT_%,%,$(FUSION_PROFILE_DEFINES))
FUSION_PROFILE_DEFINES := $(filter-out FUSION_DEFAULT_SUPPORTED, $(FUSION_PROFILE_DEFINES))

FUSION_PROFILE_DEFINES += $(LOCAL_CUSTOMISATION_OPTIONS)

# Remove duplicates
FUSION_PROFILE_DEFINES := $(sort $(FUSION_PROFILE_DEFINES))

# If using a private mw project, display the difference with the official one
ifeq (YES, $(PROJECT_USE_PRIVATE_MW_PROJECT))
  LOCAL_FUSION_PROFILE_DEFINES_REMOVE := $(filter-out $(FUSION_PROFILE_DEFINES), $(LOCAL_ORIG_FUSION_PROFILE_DEFINES))  
  LOCAL_FUSION_PROFILE_DEFINES_ADD := $(filter-out $(LOCAL_ORIG_FUSION_PROFILE_DEFINES), $(FUSION_PROFILE_DEFINES))
endif

