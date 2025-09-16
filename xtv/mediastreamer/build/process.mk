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
#  File Name    :  process.mk
#  Type of file :  makefile
#  Description  :  Generic makefile to create processes.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.15 $$Author: keithharper $$Date: 2005/10/17 10:55:07 $
#
##############################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                                 Description
#  ----                                 -----------
#  PROCESS_DIR                          Directory holding the makefile for the 
#                                       process.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Descriptionbaseline:NDS_INTEL_X86_WIN_STBS_01_4.5.0.3_0.6REL_stdinc_test@\FUSIONOS_PROJECTS
#  ----                                 -----------
#  COMMANDS_RM                          NDS implementation of the rm -f shell command
#  COMMON_C_OBJECTS                     List of C objects to be used in the build
#  COMPONENT_NAME                       Name of the process
#  COMPONENT_PREBUILT_OBJECTS           List of pre-built objects and/or libraries
#  COMPONENT_SOURCE_LIBRARIES           List of libraries to be used, produced
#                                       from source
#
#  NDS_BUILD_ROOT                       Build workspace root
#  NDS_PLATFORM                         Name of the platform, e.g. bcm97038
#  NDS_ROOT                             Workspace root
#
#  PLATFORM_BUILD_PROCESS_FROM_OBJECTS  Function to create a process from 
#                                       a list of objects
#  PLATFORM_LIB_PREFIX                  Toolset-specific library prefix
#  PLATFORM_LIB_SUFFIX                  Toolset-specific library suffix
#
#  PROJECT_PREBUILT_LIBRARIES           List of pre-built libraries. If a library
#                                       required by a process is in
#                                       the pre-build list, then the
#                                       library will not be built from
#                                       source.
#
#  STB_PROCESS_LIBRARIES                STB-specific list of libraries to be used
#
##############################################################################

##################################################################
#
# Error checking for this makefile - what does it depend on,
# is that defined? If not, force an error!
#
##################################################################
CALL_FROM_PROCESS=YES

ifeq (,$(strip $(COMPONENT_NAME)))
  $(error ERROR: COMPONENT_NAME not defined.)
endif

ifeq (,$(COMPONENT_OUTPUT_PATH))
  $(error ERROR: COMPONENT_OUTPUT_PATH not defined.)
else
  ifeq (win32, $(NDS_HOST))
    COMPONENT_OUTPUT_PATH := $(shell /bin/cygpath -u $(COMPONENT_OUTPUT_PATH))
  endif
endif

# Check if the process should in fact be a shared library
ifeq (shared, $(NDS_LINK_TYPE))
  NDS_LINK_TYPE_$(COMPONENT_NAME):=shared
endif
ifeq ($(COMPONENT_NAME),$(filter $(COMPONENT_NAME),$(PROJECT_SHARED_LIBS)))
  NDS_LINK_TYPE_$(COMPONENT_NAME):=shared
endif

# Helper libraries are prebuilt in the fusionos platform and linked with processes 
# except if user explicitely decides to build them or part of them
ifneq (,$(NDS_OVERRIDE_PLATFORM_LIBS))
  LOCAL_MSG:=OVERRIDING the following helper libraries
  LOCAL_MSG2:=$(NDS_OVERRIDE_PLATFORM_LIBS)
  $(call WARNING,LOCAL_MSG LOCAL_MSG2)
  COMPONENT_SOURCE_LIBRARIES+=$(NDS_OVERRIDE_PLATFORM_LIBS)
endif

ifeq ($(PROJECT_ENABLE_PUBLICLIBS),YES)
  include $(NDS_ROOT)/projects/$(PROJECT_PARENT)/publiclibs.mk
else
  include $(NDS_ROOT)/libraries.mk
endif

ifdef COMPONENT_PRIVATELIBS
  include privatelibs.mk
  LOCAL_MSG:=INFO: including $(LOCAL_FILE)
  $(call WARNING,LOCAL_MSG)
endif

PROCESS_OR_LIBRARY_OUTPUT_PATH := $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(COMPONENT_NAME))/components/$(COMPONENT_OUTPUT_PATH)

##################################################################
#
# Includes needed by this makefile.
#
##################################################################

include $(NDS_ROOT)/common.mk

##################################################################
#
# External Targets.
#
##################################################################

##################################################################
#
# Define the phony targets.
#
##################################################################
.PHONY: all

ifeq (shared, $(NDS_LINK_TYPE_$(COMPONENT_NAME)))
  LOCAL_PROCESS_NAME:=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(PLATFORM_LIB_PREFIX)$(COMPONENT_NAME)$(PLATFORM_LIB_DYN_SUFFIX)
  export NDS_LIB_TYPE:=shared
else
  LOCAL_PROCESS_NAME:=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(COMPONENT_NAME)$(PLATFORM_EXE_SUFFIX)
  export NDS_LIB_TYPE:=
endif

all:: create_output_repository create_filesystem $(LOCAL_PROCESS_NAME) $(LINT_TARGET) gcov_link_source_files

.PHONY: link_only
link_only:: create_filesystem clean_link $(LOCAL_PROCESS_NAME)

##################################################################
#
# Rule to create a process. Note that processes are placed in the
# build tree. A process depends on input object files, libraries
# specified in the component makefile and libraries for this
# platform. Actions to take on building a process are defined in
# PLATFORM_BUILD_PROCESS_FROM_OBJECTS in the platform makefile.
#
##################################################################

##################################################################
# Look for libraries which have a library_options.mk file and
# include the file. It may contain informations which are
# necessary at link time
###################################################################
COMPONENT_SHARED_SUBLIBS:=
COMPONENT_SHARED_PREBUILT_SUBLIBS:=
LOCAL_PROCESS_INCLUDE:=$(foreach lib, $(COMPONENT_SOURCE_LIBRARIES), $(wildcard $(NDS_ROOT)/components/$(LIBRARIES_DIR_$(lib))/library_options.mk))

include $(LOCAL_PROCESS_INCLUDE)

COMMON_LIBRARIES += $(foreach lib,$(COMPONENT_SHARED_SUBLIBS),$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(lib))/dyn/components/$(LIBRARIES_DIR_$(lib))/$(PLATFORM_LIB_PREFIX)$(lib)$(PLATFORM_LIB_DYN_SUFFIX))
COMMON_LIBRARIES += $(COMPONENT_PREBUILT_SHARED_SUBLIBS)

# Add to pre-requisites
COMMON_LIBRARIES+=$(PLATFORM_PROCESS_LIBRARIES)

# Case of DIAG_BINARY_MODE
ifeq (YES, $(DIAG_BINARY_MODE))
  COMMON_C_OBJECTS+=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/.diag/$(NDS_BUILD_TYPE_DEFAULT)/diag_binary_md5.o
endif

ifeq (shared, $(NDS_LINK_TYPE_$(COMPONENT_NAME)))
$(LOCAL_PROCESS_NAME): $(COMMON_C_OBJECTS) $(COMMON_LIBRARIES)
	$(PLATFORM_BUILD_DYN_LIBRARY_FROM_OBJECTS)
	$(LOCAL_PROCESS_COPY_SHARED_LIBRARY)
else
$(LOCAL_PROCESS_NAME):: $(COMMON_C_OBJECTS) $(COMMON_LIBRARIES)
	$(PLATFORM_BUILD_PROCESS_FROM_OBJECTS)
	$(LOCAL_PROCESS_STRIP_PROCESS)
$(LOCAL_PROCESS_NAME)::
	$(LOCAL_PROCESS_COPY_TO_FILESYSTEM)
endif
##################################################################
#
# Rule to remove the debug information from a process. 
# Note that the original processes are kept in a directory 
# to allow debugging
#
##################################################################
NDS_STRIP_PROCESS:=YES
ifeq (YES,$(NDS_STRIP_PROCESS))
  ifeq (,$(PLATFORM_STRIP))
    LOCAL_MSG1:= No stripping utility is defined for $(NDS_PLATFORM). Please contact the platform owner
    LOCAL_MSG2:= Debug information will NOT be removed from the process.
    $(call WARNING,LOCAL_MSG1 LOCAL_MSG2)
    override NDS_STRIP_PROCESS:=NO
  endif
endif

ifeq (YES,$(NDS_STRIP_PROCESS))
define LOCAL_PROCESS_STRIP_PROCESS
	$(COMMANDS_MKDIR) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/unstripped_processes
	$(COMMANDS_CP) $@ $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/unstripped_processes/$(notdir $@)
    @echo Removing debug information from $@
	$(PLATFORM_STRIP) $@
endef
else
define LOCAL_PROCESS_STRIP_PROCESS
	$(COMMANDS_MKDIR) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/unstripped_processes
	$(COMMANDS_CP) $@ $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/unstripped_processes/$(notdir $@)
endef
endif

define LOCAL_PROCESS_COPY_TO_FILESYSTEM
   @echo Copying $@ to file system
   $(COMMANDS_CP) $(CP_OPTIONS) $@ $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin/$(notdir $@)
endef

define LOCAL_PROCESS_COPY_SHARED_LIBRARY
    $(call COMMANDS_MKDIR_EX,$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/lib)
    $(COMMANDS_CP) $@ $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/lib/$(notdir $@)
endef


##################################################################
#
# clean removes output process in the build tree.
#
##################################################################
clean:: clean_link

clean_link::
	$(RM) $(LOCAL_PROCESS_NAME)

##################################################################
# End of File.
##################################################################
