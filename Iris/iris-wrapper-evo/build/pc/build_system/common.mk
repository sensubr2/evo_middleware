#############################################################################
#  Copyright (c) 2020  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##################################################################################
#
#  File Name    :  common.mk
#  Type of file :  makefile
#  Description  :  makefile common to building all processes and libraries.
#
##################################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                             Description
#  ----                             -----------
#  COMMON_C_DEPENDENCIES            List of common C dependencies
#  COMMON_C_OBJECTS                 List of common C objects
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                             Description
#  ----                             -----------
#  COMPONENT_NAME                   Externally-defined name of the component
#                                   library.
#
#  COMMANDS_MKDIR_EX                NDS implementation of mkdir -p shell command
#  COMMANDS_RM                      NDS implementation of rm shell command
#  COMMANDS_RMDIR                   NDS implementation of rmdir shell command
#
##################################################################################
ifeq (,$(DAI_ROOT))
    $(error ERROR: NDS_ROOT not defined.)
endif

ifeq (,$(strip $(COMPONENT_C_FILES)))
    LOCAL_MSG:= COMPONENT_C_FILES not defined
    $(call WARNING,LOCAL_MSG)
endif

ifeq (,$(strip $(COMPONENT_NAME)))
  $(error ERROR: COMPONENT_NAME is not defined)
endif

##################################################################
#
# Include gcov and profiling lib symbols in the instrumented library
#
##################################################################
ifeq ($(DAI_IS_GCOV_ENABLED),YES)
    # If DAI_IS_GCOV_ENABLED is set to YES, then by default GCOV is enabled for
    # all library components and process component.
    # Set the flag, unless it's already been set.
    NDS_GCOV_$(COMPONENT_NAME) ?= YES
endif

include $(DAI_BUILD_SYSTEM_DIR)/defines.mk

##################################################################
#
## Empty all targets.
#
###################################################################
all::

rebuild:: clean all

check::

clean::

clobber::

create_output_repository::

create_filesystem::

install:: all

link_include::

link_only::

##################################################################
#
# Clear the suffix database completely.
# Suffixes are defined in the platform makefile.
#
# ##################################################################
#
.SUFFIXES:

include $(DAI_BUILD_SYSTEM_DIR)/commands.mk
# For PC based, added own platform.mk
# In case of STB platform, platform.mk file is used from the respective toolchain path
ifeq (PC, $(findstring PC, $(DAI_PLATFORM)))
    include $(DAI_BUILD_SYSTEM_DIR)/toolchain/$(DAI_PLATFORM)/platform.mk
else
    include $(DAI_BUILD_SYSTEM_DIR)/toolchain/$(DAI_PLATFORM)/platform_cfg/linux/setenv.mk
    include $(DAI_BUILD_SYSTEM_DIR)/toolchain/$(DAI_PLATFORM)/platform_cfg/linux/platform.mk
    LOCAL_PLATFORM_PROCESS_LD_FLAGS += -lstdc++
endif

ifeq (gcc, $(findstring gcc, $(LOCAL_PLATFORM_CC) $(PLATFORM_CC)))
  ifeq (,$(DAI_SRC_SUFFIX))
    DAI_SRC_SUFFIX := i
  endif
endif


LOCAL_C_FILES := $(basename $(COMPONENT_C_FILES))

COMMON_C_OBJECTS := $(LOCAL_C_FILES:%=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX))


##################################################################
#
# Set up the suffixes so that GNU make can run without using
# its internal suffix database. Effectively the -r command line
# option but within GMAKE.
#
##################################################################
# Setup make system to recognise suffixes.

.SUFFIXES: .c \
 .C \
 .cc \
 .cpp \
 .h \
 $(PLATFORM_OBJ_SUFFIX) \
 $(PLATFORM_LIB_SUFFIX) \
 $(PLATFORM_DEPS_SUFFIX) \
 $(DAI_SRC_SUFFIX)


ifeq ($(NDS_BUILD_DEPENDENCY),NO)
  PLATFORM_CC_BUILD_DEPENDENCY:=
  PLATFORM_CPP_BUILD_DEPENDENCY:=
endif

define LOCAL_COMPILE_C
  $(PLATFORM_CC_BUILD_DEPENDENCY)
  $(PLATFORM_CC_BUILD_OBJECT)
endef

define LOCAL_COMPILE_CPP
  $(PLATFORM_CPP_BUILD_DEPENDENCY)
  $(PLATFORM_CPP_BUILD_OBJECT)
endef

# GCC version in RHEL7 does not support source and object files in different directory.
# So we symlink each source file into output directory during build time if GCOV enabled.
# Note: GCC version 9 supports src and obj in different directory '-fprofile-abs-path'
define GCOV_SYMLINK_SRC_FILES
  $(COMMANDS_LN) $(realpath $<) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$<
endef

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX) : %.c
ifeq ($(NDS_GCOV_$(COMPONENT_NAME)),YES)
	$(GCOV_SYMLINK_SRC_FILES)
endif
	$(LOCAL_COMPILE_C)

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX) : %.cpp
ifeq ($(NDS_GCOV_$(COMPONENT_NAME)),YES)
	$(GCOV_SYMLINK_SRC_FILES)
endif
	$(LOCAL_COMPILE_CPP)

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX) : %.cc
ifeq ($(NDS_GCOV_$(COMPONENT_NAME)),YES)
	$(GCOV_SYMLINK_SRC_FILES)
endif
	$(LOCAL_COMPILE_CPP)

##################################################################
#
# Common Rules.
#
###################################################################

######################################################
#
# Define the phony targets.
#
#######################################################

.PHONY: clean
.PHONY: clean_all
.PHONY: clean_preprocessed
.PHONY: rebuild
.PHONY: create_output_repository
.PHONY: clobber

#############################################################
#
# clean target removes all object and dependency files
# from the build tree.
#
#############################################################
clean_all::

clean::

clean_preprocessed::

#############################################################
#
# Create the directory where the build products will go.
#
##############################################################
create_output_repository::
	$(call COMMANDS_MKDIR_EX,$(PROCESS_OR_LIBRARY_OUTPUT_PATH))

COMMON_LIBRARIES:=
COMMON_LIBS:=

COMMON_LIBS+=$(foreach lib, $(LIBRARIES_SOURCE_LIBRARIES), $(DAI_BUILD_ROOT)/components/$(LIBRARIES_DIR_$(lib))/$(PLATFORM_LIB_PREFIX)$(lib)$(PLATFORM_LIB_SUFFIX))
COMMON_LIBS+=$(foreach lib,$(LIBRARIES_PREBUILT_LIBRARIES_REL),$(DAI_BUILD_ROOT)/components/$(LIBRARIES_DIR_$(lib))/$(PLATFORM_LIB_PREFIX)$(lib)$(PLATFORM_LIB_SUFFIX))
COMMON_LIBS := $(strip $(COMMON_LIBS))

define setLinkOrder
  $(strip $(filter $(1),$(LIBRARIES_PREBUILT_LIBRARIES_ABS)))
  $(strip $(filter %/$(PLATFORM_LIB_PREFIX)$(1)$(PLATFORM_LIB_SUFFIX),$(COMMON_LIBS)))
  $(strip $(filter %/$(PLATFORM_LIB_PREFIX)$(1)$(PLATFORM_LIB_DYN_SUFFIX),$(COMMON_LIBS)))
endef

COMMON_LIBRARIES:=$(foreach lib,$(strip $(COMPONENT_SOURCE_LIBRARIES)),$(call setLinkOrder,$(lib)))
COMMON_LIBRARIES:= $(strip $(COMMON_LIBRARIES))

