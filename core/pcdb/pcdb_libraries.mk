#########################
# PCDB SUB MODULES  #                              
#########################

LIBRARIES_MAKEDIR_pcdb_comp := $(LIBRARIES_SRCDIR_pcdb)/src
LIBRARIES_OUTDIR_pcdb_comp := $(LIBRARIES_SRCDIR_pcdb)/pcdb_comp

COMPONENT_CC_DEFINES += 
ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
  DEBUG_LEVEL_pcdb_comp:=debug
  DEBUG_LEVEL_gsa_plugin:=debug
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  DEBUG_LEVEL_pcdb_comp:=debug
  DEBUG_LEVEL_gsa_plugin:=debug
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif
ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif

#Compiler defines
# Warning as errors for MIPS 4.5
ifeq ($(NDS_PLATFORM),mbot)
COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
endif


