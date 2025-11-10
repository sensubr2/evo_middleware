#############################################################################
#  Copyright (c) 2022  : Synamedia Ltd
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
#  ##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile IRIS-EVO implementation using
#                  evolution middleware build system.
#
##############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version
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
#  IRIS_IMPL_DIR                        Absolute path to iris-impl directory
#  LIBRARY_MK_FILE_PATH                 Absolute path to library.mk of the build system
#  LIBRARY_DIR_MKFILE_PATH              Path to .mk file which specifies path to
#                                       makefile of all component sub-libraries.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  DAI_ROOT                             Root directory
#
##############################################################################

ifeq (,$(strip $(COMPONENTS_DIR)))
    $(error "COMPONENTS_DIR must be set")
else
    $(warning INFO: COMPONENTS_DIR is '$(COMPONENTS_DIR)')
endif

$(warning INFO: CUSTOMER is '$(CUSTOMER)')
$(warning INFO: TARGET is '$(TARGET)')
$(warning INFO: NDS_PLATFORM is '$(NDS_PLATFORM)')

# Below are build system specific paths so we export it from the top level
# build system specific makefile. sub-library makefiles use these variables
# to access these files so that those sub-library makefiles can be build
# system independent.
# These paths must be absolute since the build system directories could be
# in different locations depending on build system.

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk


export IRIS_IMPL_DIR := $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_iris-wrapper-evo)
export LIBRARY_MK_FILE_PATH := $(NDS_ROOT)/library.mk
export LIBRARY_DIR_MKFILE_PATH := $(IRIS_IMPL_DIR)/build/evolution/iris-impl-libraries-path.mk
export PROJECT_DEFINES_MK_PATH := $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
export IRIS_IMPL_PLATFORM_CONFIG_PATH := $(IRIS_IMPL_DIR)/config/projects/$(CUSTOMER)/$(TARGET)

#*********************************************************
# List of paths needed by IRIS-2.0 makefiles
#*********************************************************
export LIBIRIS_REL_TO_IMPL_DIR:=deps/iris-sdk
export LIBIRIS_REL_DIR:=$(LIBRARIES_SRCDIR_iris-wrapper-evo)/$(LIBIRIS_REL_TO_IMPL_DIR)
export LIBIRIS_DIR:=$(COMPONENTS_DIR)/$(LIBIRIS_REL_DIR)


export EVO_IRIS_LIBRARIES_PATH_MK:=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_iris-wrapper-evo)/build/evolution/iris-impl-libraries-path.mk

# To build 'stub' and 'simulator' implementation of MPL
export IRIS_MPL_STUBSIM_BLDCFG_FILE_PATH := $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_iris-wrapper-evo)/build/config/mpl-stubsim-build-config.mk

#*********************************************************
# List of make files to be included.
#*********************************************************
# Get the path for all the IRIS_IMPL sub-libraries
include iris-impl-libraries-path.mk

include $(IRIS_IMPL_DIR)/projects/iris_defines.mk
include $(IRIS_IMPL_DIR)/build/iris-impl-ems-flags.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=iris-wrapper-evo

#*********************************************************
# Compiler defines for this component
#*********************************************************

#*********************************************************
# List of libraries required by this component:
#*********************************************************
# iris-impl-libraries-list.mk sets 'COMPONENT_SOURCE_LIBRARIES'
include $(IRIS_IMPL_DIR)/build/iris-impl-libraries-list.mk

#*********************************************************
# Include paths for this component
#*********************************************************

#*********************************************************
# Build options
#*********************************************************
#*********************************************************
# evolution build system needs DEBUG_LEVEL to be set for
# all sub-libraries when building in debug_selected mode.
# Below foreach loop sets DEBUG_LEVEL for all sub-libraries
# being built to $(NDS_BUILD_TYPE) which is passed as input
# by evolution build system. If a specifc sub-library need
# to be built with different debug level, then it must be
# overrided similar to the commented example shown below.
# Supported values are 'debug' and 'release'.
#*********************************************************
$(foreach SUB_LIB_NAME, $(COMPONENT_SOURCE_LIBRARIES), $(eval DEBUG_LEVEL_$(SUB_LIB_NAME) := $$(NDS_BUILD_TYPE)))

# Keep overrides below this line as shown in commented example below
# DEBUG_LEVEL_iris-impl-api := debug

#*********************************************************
# List of files to be compiled.
#*********************************************************

#*********************************************************
# build_system specific steps such as copying config files
#*********************************************************
.PHONY: install checkdeps build_kbooster

# Copy all the configuration files to evolution build specific config path
# in build output directory
install: checkdeps all build_kbooster
	@echo "Copying IRIS-IMPL cfg files to config dir"
	mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config
	cp -f $(IRIS_IMPL_DIR)/config/*.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/
	@echo "Platform specific cfg values override with default iris-impl config"
	$(IRIS_IMPL_DIR)/scripts/projects-config-override.sh $(IRIS_IMPL_PLATFORM_CONFIG_PATH)
	@echo "Copying overrided IRIS-IMPL platform specific cfg file to config dir"
	-ls -l $(IRIS_IMPL_PLATFORM_CONFIG_PATH)
	-cp -f $(IRIS_IMPL_PLATFORM_CONFIG_PATH)/iris_impl.cfg $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/config/
	-rm -f $(IRIS_IMPL_PLATFORM_CONFIG_PATH)/iris_impl.cfg

build_kbooster:
ifeq (KERNEL_THREAD_BOOSTER_SUPPORT, $(findstring KERNEL_THREAD_BOOSTER_SUPPORT, $(PROJECT_DEFINES)))
	@echo "Doing Kernel Thread booster compilation"
	cd $(IRIS_IMPL_DIR)/stb-tools/kthread-booster && $(MAKE)
	cp $(NDS_BUILD_ROOT)/components/$(LIBRARIES_SRCDIR_iris-wrapper-evo)/bin/kthread-booster $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/fs/NDS/bin/
	@echo "Kernel Thread Booster compilation done"
endif

ifeq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
checkdeps:
	@echo "Checking if required artifact dependencies are present ..."
	$(IRIS_IMPL_DIR)/scripts/check-deps.sh
else
checkdeps:
	@echo "Not building for IRIS 2.0 split arch, will use dai-sdk-evo"
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

##################################################################
# End of File.
##################################################################
