#############################################################################
#  Copyright (c) 2020  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  library.mk
#  Type of file :  makefile
#  Description  :  Generic makefile to create libraries
#
###############################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                          Description
#  ----                          -----------
#  LIBRARY_NAME                  Component library name with
#                                toolset-specific prefix and suffix added.
#
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Externally-defined name of the
#                                       component library.
#  COMPONENT_LIBRARY_NAME               Optional. If defined, replaces
#                                       the default which is derived
#                                       from the COMPONENT_NAME.
#  COMPONENT_SOURCE_LIBRARIES           List of libraries to be used
#  DAI_ROOT                             Workspace root.
#  PLATFORM_LIB_PREFIX                  Toolset-specific library prefix.
#  PLATFORM_LIB_SUFFIX                  Toolset-specific library suffix.
#  PROCESS_OR_LIBRARY_OUTPUT_PATH       Path where the library will be stored
#  COMMON_C_OBJECTS                     List of objects derived from C files
#                                       in COMPONENT_C_FILES.
#  PLATFORM_BUILD_LIBRARY_FROM_OBJECTS  Toolset rule to build the library from
#                                       the given objects.
#  COMMANDS_RM                          DAI implementation of rm shell command.
#
###############################################################################

ifeq (,$(strip $(COMPONENT_NAME)))
  $(error ERROR: COMPONENT_NAME is not defined)
endif

##################################################################
#
# Includes needed to define this makefile.
#
###################################################################

include $(DAI_BUILD_SYSTEM_DIR)/libraries.mk

PROCESS_OR_LIBRARY_OUTPUT_PATH := $(DAI_BUILD_ROOT)/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))

##################################################################
#
# Includes needed by this makefile.
#
###################################################################

include $(DAI_BUILD_SYSTEM_DIR)/common.mk

##################################################################
#
# Construct the "real" lib name from the name given in the component
# makefile. If COMPONENT_LIBRARY_NAME is defined then use it, else use
# the COMPONENT_NAME.
#
# This enables a single makefile to decide the name to be given to the
# library.
#
##################################################################

ifeq (,$(strip $(COMPONENT_LIBRARY_NAME)))
  LIBRARY_NAME := $(PLATFORM_LIB_PREFIX)$(COMPONENT_NAME)$(PLATFORM_LIB$(DYN)_SUFFIX)
else
  LIBRARY_NAME := $(PLATFORM_LIB_PREFIX)$(COMPONENT_LIBRARY_NAME)$(PLATFORM_LIB$(DYN)_SUFFIX)
endif

# Define the phony targets.
.PHONY: all
all:: create_output_repository $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME)


$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME): $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp_$(LIBRARY_NAME)
	echo In library.mk, target = $@
	$(COMMANDS_CP) -p $^ $@

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp_$(LIBRARY_NAME): $(filter %.c, $(COMPONENT_C_FILES)) $(filter %.m, $(COMPONENT_C_FILES)) $(filter %.cpp, $(COMPONENT_C_FILES)) $(COMMON_LIBRARIES)
	$(MAKE) -j $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp2_$(LIBRARY_NAME)
	$(COMMANDS_CP) -p $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp2_$(LIBRARY_NAME) $@

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp2_$(LIBRARY_NAME): $(COMMON_C_OBJECTS) $(COMMON_LIBRARIES)
	$(PLATFORM_BUILD$(DYN)_LIBRARY_FROM_OBJECTS)


