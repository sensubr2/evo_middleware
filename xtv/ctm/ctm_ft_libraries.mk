LIBRARIES_MAKEDIR_ctm_ft_ft := $(XTV_PATH)/xtvser/ctm/FT/src
LIBRARIES_OUTDIR_ctm_ft_ft := $(XTV_PATH)/xtvser/ctm/FT

LIBRARIES_MAKEDIR_ctm_ft_ctm := $(XTV_PATH)/xtvser/ctm/CTM/src
LIBRARIES_OUTDIR_ctm_ft_ctm := $(XTV_PATH)/xtvser/ctm/CTM

LIBRARIES_MAKEDIR_ctm_ft_internals := $(XTV_PATH)/xtvser/ctm/Internals/src
LIBRARIES_OUTDIR_ctm_ft_internals := $(XTV_PATH)/xtvser/ctm/Internals

LIBRARIES_MAKEDIR_ctm_ft_externals := $(XTV_PATH)/xtvser/ctm/Externals/src
LIBRARIES_OUTDIR_ctm_ft_externals := $(XTV_PATH)/xtvser/ctm/Externals

LIBRARIES_MAKEDIR_ctm_ft_labrat_simulators := $(XTV_PATH)/xtvser/ctm/test/labrat/src
LIBRARIES_OUTDIR_ctm_ft_labrat_simulators := $(XTV_PATH)/xtvser/ctm/test/labrat

COMPONENT_INCLUDE_PATHS += . ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/Internals/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/Externals/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/FT/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/CTM/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/flm/FTF/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/mediastreamer/inc

ifeq ($(LABRAT),TRUE)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/Platforms/PC/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/test/labrat/inc
COMPONENT_CC_DEFINES += CTM_MW_CORE
COMPONENT_CC_DEFINES += CTM_LABRAT
else
ifeq ($(MIDDLEWARE), core)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/flm/FLM/flm_mor/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/Platforms/MOR/include
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/tools/cots/cygwin_win32/usr/lib/gcc/i686-pc-cygwin/3.4.4/include/c++
COMPONENT_CC_DEFINES += CTM_MW_CORE
else
ifeq ($(MIDDLEWARE), otv)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/flm/FLM/flm_otv/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/Platforms/Hermes/include
COMPONENT_CC_DEFINES += CTM_MW_OTV
else
$(warning unknown MIDDLEWARE $(MIDDLEWARE))
# Arbitrarily take CORE as default
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/ctm/Platforms/MOR/include
COMPONENT_CC_DEFINES += CTM_MW_CORE
endif
endif
endif


COMPONENT_CC_DEFINES += HTTP_FILE_ENUMERATOR NEW_IMPEXP_INT

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif
