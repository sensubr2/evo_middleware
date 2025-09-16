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
#  File Name    :  library.mk
#  Type of file :  makefile
#  Description  :  Generic makefile to create libraries
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.10 $$Author: keithharper $$Date: 2005/09/28 14:03:52 $
#
##############################################################################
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
#  NDS_ROOT                             Workspace root.
#  PLATFORM_LIB_PREFIX                  Toolset-specific library prefix.
#  PLATFORM_LIB_SUFFIX                  Toolset-specific library suffix.
#  PROCESS_OR_LIBRARY_OUTPUT_PATH       Path where the library will be stored
#  COMMON_C_OBJECTS                     List of objects derived from C files 
#                                       in COMPONENT_C_FILES.
#  PLATFORM_BUILD_LIBRARY_FROM_OBJECTS  Toolset rule to build the library from 
#                                       the given objects.
#  COMMANDS_RM                          NDS implementation of rm shell command.
#
##############################################################################

##################################################################
#
# Error checking for this makefile - what does it depend on,
# is that defined? If not, force an error!
#
##################################################################

ifeq (,$(strip $(COMPONENT_NAME)))
  $(error ERROR: COMPONENT_NAME is not defined)
endif

# The COMPONENT_OUTPUT_PATH is no longer specified in the makefile for
# the library, it is obtained from libraries.mk.
#
ifneq (,$(strip $(COMPONENT_OUTPUT_PATH)))
  $(error ERROR: COMPONENT_OUTPUT_PATH is defined : $(COMPONENT_OUTPUT_PATH), this should not be defined.)
endif

##################################################################
#
# Include gcov and profiling lib symbols in the instrumented library
#
##################################################################
ifeq ($(NDS_GCOV_$(COMPONENT_NAME)),YES)
  ifneq (,$(wildcard $(NDS_GCOV_PATH)/$(PLATFORM_LIB_PREFIX)NDS_gcov$(PLATFORM_LIB_SUFFIX)))
    COMPONENT_PREBUILT_OBJECTS+=$(NDS_GCOV_PATH)/$(PLATFORM_LIB_PREFIX)NDS_gcov$(PLATFORM_LIB_SUFFIX)
    COMPONENT_SOURCE_LIBRARIES+=$(NDS_GCOV_PATH)/$(PLATFORM_LIB_PREFIX)NDS_gcov$(PLATFORM_LIB_SUFFIX)
    COMPONENT_CC_INHERITABLE_DEFINES+=NDS_GCOV_ENABLED
    COMPONENT_CC_DEFINES+=NDS_GCOV_ENABLED
  else
    ifneq (,$(wildcard $(NDS_GCOV_PATH)/$(PLATFORM_LIB_PREFIX)gcov$(PLATFORM_LIB_SUFFIX)))
      COMPONENT_PREBUILT_OBJECTS+=$(NDS_GCOV_PATH)/$(PLATFORM_LIB_PREFIX)gcov$(PLATFORM_LIB_SUFFIX)
      COMPONENT_SOURCE_LIBRARIES+=$(NDS_GCOV_PATH)/$(PLATFORM_LIB_PREFIX)gcov$(PLATFORM_LIB_SUFFIX)
      COMPONENT_CC_INHERITABLE_DEFINES+=NDS_GCOV_ENABLED
      COMPONENT_CC_DEFINES+=NDS_GCOV_ENABLED
    else
      LOCAL_MSG:=GCOV is not available on $(NDS_PLATFORM)
      $(call WARNING,LOCAL_MSG)
    endif
  endif
endif

ifeq ($(NDS_OPROF_$(COMPONENT_NAME)),YES)
  COMPONENT_SOURCE_LIBRARIES+=NDS_profiling
endif

##################################################################
#
# Includes needed to define this makefile.
#
##################################################################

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

# It is possible to override an official library path by setting in the project-specific libraries.mk
# the variable OVERRIDE_LIBRRAIES_DIR_<lib> to the desired path.
ifneq ( ,$(strip $(OVERRIDE_LIBRARIES_DIR_$(COMPONENT_NAME))))
  override LIBRARIES_DIR_$(COMPONENT_NAME) := $(OVERRIDE_LIBRARIES_DIR_$(COMPONENT_NAME))
endif

# Until all components use LIBRARIES_DIR_$(COMPONENT_NAME) instead of LIBRARIES_MAKEDIR_$(COMPONENT_NAME)
# we need to make sure that LIBRARIES_DIR_$(COMPONENT_NAME) is set to the correct value
ifeq ( ,$(strip $(LIBRARIES_DIR_$(COMPONENT_NAME))))
  ifeq ( ,$(strip $(LIBRARIES_MAKEDIR_$(COMPONENT_NAME))))
    $(error ERROR: LIBRARIES_DIR_$(COMPONENT_NAME) is not defined in $(NDS_PROJECT)/libraries.mk)
  else
    LOCAL_MSG:= LIBRARIES_MAKEDIR_$(COMPONENT_NAME) is deprecated. 
    LOCAL_MSG2 := Please use LIBRARIES_DIR_$(COMPONENT_NAME) instead.
    $(call WARNING, LOCAL_MSG LOCAL_MSG2)
    LIBRARIES_DIR_$(COMPONENT_NAME) := $(LIBRARIES_MAKEDIR_$(COMPONENT_NAME))
  endif
endif
##################################################################
#
# When building a sublibrary, options are defined in a sublib_options.mk file
# generated during the parent library build with the get_options target
# defined in $(NDS_ROOT)/libraries.mk
#
# It is important to include this before setting the PROCESS_OR_LIBRARY_OUTPUT_PATH
# because the NDS_BUILD_TYPE_$(COMPONENT_NAME) is defined there.
#
##################################################################
COMPONENT_PREBUILT_SHARED_SUBLIBS :=
-include $(NDS_ROOT)/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))/library_options.mk
-include $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))/sublib_options.mk

# Check if the library should be a shared library
ifeq ($(COMPONENT_NAME),$(filter $(COMPONENT_NAME),$(PROJECT_SHARED_LIBS)))
  NDS_LINK_TYPE_$(COMPONENT_NAME):=shared
endif

ifeq (shared, $(NDS_LIB_TYPE))
  NDS_LIB_TYPE_$(COMPONENT_NAME):=$(NDS_LIB_TYPE)
endif
ifeq (shared ,$(NDS_LINK_TYPE_$(COMPONENT_NAME)))
    DYN := _DYN
    LIBRARY_DYN_OUTDIR_$(COMPONENT_NAME) := dyn
endif
  
ifeq (shared ,$(NDS_LIB_TYPE_$(COMPONENT_NAME)))
    LIBRARY_DYN_OUTDIR_$(COMPONENT_NAME) := dyn
endif


PROCESS_OR_LIBRARY_OUTPUT_PATH := $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(COMPONENT_NAME))/$(LIBRARY_DYN_OUTDIR_$(COMPONENT_NAME))/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))

include $(NDS_ROOT)/common.mk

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

##################################################################
#
# External Targets.
#
##################################################################

#
# Define the phony targets.
#
.PHONY: all
all:: create_output_repository $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME) copy_dynamic_libraries $(LINT_TARGET) gcov_link_source_files copy_upnp_services

ifneq (,$(COMPONENT_PREBUILT_SHARED_SUBLIBS))
copy_dynamic_libraries::
	$(call COMMANDS_MKDIR_EX,$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/lib)
	-for lib in $(COMPONENT_PREBUILT_SHARED_SUBLIBS);\
	do\
		$(COMMANDS_CP) -df $$lib $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/lib/;\
		$(COMMANDS_CP) -df $$lib.* $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/lib/;\
	done
endif
ifeq (shared ,$(NDS_LINK_TYPE_$(COMPONENT_NAME)))
copy_dynamic_libraries::
	$(call COMMANDS_MKDIR_EX,$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/lib)
	$(COMMANDS_CP) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/lib/
else
copy_dynamic_libraries::
endif

##################################################################
#
# Rule to create a library. Note that the library is output
# to the build path and is dependent on the object files.
# The actions to take on building a library are defined in
# PLATFORM_BUILD_LIBRARY_FROM_OBJECTS which is in the platform
# makefile.
#
##################################################################

##############################################################
# Rule to build a library. Note that either of COMMON_C_OBJECTS
# or COMMON_LIBRARIES could be empty.
##############################################################
ifneq ($(NDS_USE_PARALLEL_BUILD),YES)
$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME): $(COMMON_C_OBJECTS) $(COMMON_LIBRARIES)
	echo In library.mk, target = $@
	$(PLATFORM_BUILD$(DYN)_LIBRARY_FROM_OBJECTS)
else
#Temporary solution to enable parallel builds

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME): $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp_$(LIBRARY_NAME)
	echo In library.mk, target = $@
	cp -p $^ $@

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp_$(LIBRARY_NAME): $(filter %.c, $(COMPONENT_C_FILES)) $(filter %.m, $(COMPONENT_C_FILES))
	$(MAKE) -j $(NDS_PARALLEL) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp2_$(LIBRARY_NAME)
	cp -p $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp2_$(LIBRARY_NAME) $@

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp2_$(LIBRARY_NAME): $(COMMON_C_OBJECTS) $(COMMON_LIBRARIES)
	$(PLATFORM_BUILD$(DYN)_LIBRARY_FROM_OBJECTS)
endif
##################################################################
#
# clean removes libraries from the build tree.
#
##################################################################

ifneq ($(NDS_USE_PARALLEL_BUILD),YES)
clean::
	$(COMMANDS_RM) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME)
else
clean::
	$(COMMANDS_RM) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(LIBRARY_NAME)
	$(COMMANDS_RM) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp_$(LIBRARY_NAME)
	$(COMMANDS_RM) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/temp2_$(LIBRARY_NAME)
endif

.PHONY: copy_upnp_services
copy_upnp_services:
# create additional directories under fs/NDS
# upnp directory is being created for upnp services which are needed by some projects 
ifneq ( ,$(COMPONENT_UPNP_FILES))
	@echo "******************************************************************************************"
	@echo "Copy UPNP Services to $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/upnp"
	@echo "******************************************************************************************"
	@echo COMPONENT_UPNP_FILES = $(COMPONENT_UPNP_FILES)
	@mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/upnp
	@for file in $(COMPONENT_UPNP_FILES);\
	do\
		$(COMMANDS_CP) $(CP_OPTIONS) $$file $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/upnp/;\
	done
endif

##################################################################
# End of File.
##################################################################
