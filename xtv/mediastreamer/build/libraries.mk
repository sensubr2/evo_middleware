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
#  File Name    :  libraries.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the files 'process.mk' and
#                  'library.mk'.
#
#                  In the makefile for a process or library, the required
#                  'input' libraries are identified by the variable
#                  'COMPONENT_SOURCE_LIBRARIES'. This file
#                  (libraries.mk) is used to build the libraries if
#                  required.
#
# RULE:
# Do not use spaces in the name of a library!
#
##############################################################################
#
#  Modification History
#  --------------------
#  KHarper 23/Sep/05 If there is a libraries.mk in the project directory
#                    it will be included, and the information for libraries in
#                    this file ($(NDS_ROOT)/libraries.mk) will not be used.
#
#                    Also, if a component makefile defines
#                    COMPONENT_SOURCE_LIBRARIES, include a local
#                    libraries.mk if it exists.
#
# $Revision: 1.50 $$Author: gardnerd $$Date: 2005/11/04 15:47:29 $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
# COMPONENT_SOURCE_LIBRARIES:           A space separated list of
#                                       library names.
##############################################################################

#LOCAL_MSG1:=PROJECT_PREBUILT_LIBRARIES=$(PROJECT_PREBUILT_LIBRARIES)
#LOCAL_MSG2:=COMPONENT_SOURCE_LIBRARIES=$(COMPONENT_SOURCE_LIBRARIES)
#$(call WARNING,LOCAL_MSG1 LOCAL_MSG2)

# If a library is not in the source list, remove it from the pre-built
# list. The component has not listed this library, so we should not include
# the pre-built library to this process.
# Both PROJECT_PREBUILT_LIBRARIES and COMPONENT_PREBUILT_OBJECTS must be listed
# in COMPONENT_SOURCE_LIBRARIES to keep the link order
GLOBAL_PREBUILT_OBJECTS:=$(PROJECT_PREBUILT_LIBRARIES)
GLOBAL_PREBUILT_OBJECTS+=$(COMPONENT_PREBUILT_OBJECTS)

LIBRARIES_PREBUILT_LIBRARIES:=$(filter $(COMPONENT_SOURCE_LIBRARIES),$(GLOBAL_PREBUILT_OBJECTS))

# If a library is in the prebuilt list, remove it from the source list:
LIBRARIES_SOURCE_LIBRARIES:=$(filter-out $(GLOBAL_PREBUILT_OBJECTS),$(COMPONENT_SOURCE_LIBRARIES))

# LIBRARIES_PREBUILT_LIBRARIES can have an absolute path, if so there is no need to add a prefix
ifeq (win32, $(NDS_HOST))
    LIBRARIES_PREBUILT_LIBRARIES := $(foreach lib,$(LIBRARIES_PREBUILT_LIBRARIES),$(shell cygpath $(lib)))
endif

ifneq (,$(strip $(LIBRARIES_PREBUILT_LIBRARIES)))
  LIBRARIES_PREBUILT_LIBRARIES_ABS := $(filter /%,$(LIBRARIES_PREBUILT_LIBRARIES))
  LIBRARIES_PREBUILT_LIBRARIES_REL := $(filter-out $(LIBRARIES_PREBUILT_LIBRARIES_ABS),$(LIBRARIES_PREBUILT_LIBRARIES))
endif

# Absolute path must not point to local places in non debug mode
ifneq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)),debug)
  ifeq ($(NDS_HOST),win32)
    LOCAL_PATH=$(filter-out $(NDS_ROOT_UNIX)%, $(LIBRARIES_PREBUILT_LIBRARIES_ABS))
  else
    LOCAL_PATH=$(filter-out $(NDS_ROOT)%, $(LIBRARIES_PREBUILT_LIBRARIES_ABS))
  endif  
  ifneq (,$(LOCAL_PATH))
    ifeq ($(NDS_HOST),win32)
      LOCAL_PATH:=$(filter-out $(VOB_ROOT_UNIX)/FUSIONOS%, $(LOCAL_PATH))
    else
      LOCAL_PATH:=$(filter-out $(VOB_ROOT)/FUSIONOS%, $(LOCAL_PATH))
    endif
    ifneq (,$(LOCAL_PATH))
      LOCAL_PATH:=$(filter-out $(NDS_BUILD_ROOT)/%, $(LOCAL_PATH))
    endif 
    LOCAL_PATH:=$(filter-out %gcov$(PLATFORM_LIB_SUFFIX), $(LOCAL_PATH))
    LOCAL_PATH:=$(filter-out %profiling$(PLATFORM_LIB_SUFFIX), $(LOCAL_PATH))
    ifneq (,$(LOCAL_PATH))
      $(error ERROR: Cannot use local absolute path for prebuilt libraries in non debug mode: $(LOCAL_PATH))
    endif
  endif
endif

#LOCAL_MSG1:=GLOBAL_PREBUILT_OBJECTS=$(GLOBAL_PREBUILT_OBJECTS)
#LOCAL_MSG2:=LIBRARIES_PREBUILT_LIBRARIES=$(LIBRARIES_PREBUILT_LIBRARIES)
#LOCAL_MSG3:=LIBRARIES_SOURCE_LIBRARIES=$(LIBRARIES_SOURCE_LIBRARIES)
#$(call WARNING,LOCAL_MSG1 LOCAL_MSG2 LOCAL_MSG3)

.PHONY: all
all:: $(LIBRARIES_SOURCE_LIBRARIES)

# ======================================================================
# libraries_path.mk lists all LIBRARIES_DIR_<library> official paths.
# If there is a project-specific libraries.mk, then use it
# libraries_path.mk has to be included after the project-specific 
# libraries.mk to make sure official paths are always the ones taken 
# into account
# ======================================================================
PROJECT_LIBS_MAKEFILE:=$(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/libraries.mk
ifeq (emake,$(MAKE))
    PROJECT_LIBS_MAKEFILE_EXISTS:= $(shell if [ -f $(PROJECT_LIBS_MAKEFILE) ]; then echo exists; fi;)
    ifeq ($(PROJECT_LIBS_MAKEFILE_EXISTS),exists)
       $(warning including $(PROJECT_LIBS_MAKEFILE)_emake)
       $(shell sed 's/^LIBRARIES_/export LIBRARIES_/g' < $(PROJECT_LIBS_MAKEFILE) > $(PROJECT_LIBS_MAKEFILE)_emake)
       PROJECT_LIBS_MAKEFILE:=$(PROJECT_LIBS_MAKEFILE)_emake
    endif
endif

-include $(PROJECT_LIBS_MAKEFILE)
include $(NDS_ROOT)/projects/fusion2/libraries_path.mk
-include $(NDS_ROOT)/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))/library_options.mk

# Temporary until every component includes build_options.mk in their makefile
ifeq (,$(BUILD_OPT_INCLUDED))
  LOCAL_MSG:= including build_options from libraries.mk
  $(call WARNING, LOCAL_MSG)
  ifneq (,$(wildcard $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/build_options.mk))
    include $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/build_options.mk
  else
    include $(NDS_ROOT)/projects/fusion2/build_options.mk
  endif
endif

##################################################################
#
# Options to be over-ridden must be listed BEFORE this point in the makefile.
# This if block allows options listed above to be removed at the component level.
#
##################################################################
ifdef COMPONENT_GLOBAL_DEFINES_REMOVE
LOCAL_MSG1:=$(COMPONENT_NAME) removes DEFINES: $(COMPONENT_GLOBAL_DEFINES_REMOVE)

GLOBAL_DEFINES:=\
  $(filter-out $(COMPONENT_GLOBAL_DEFINES_REMOVE),$(GLOBAL_DEFINES))

LOCAL_MSG2:=COMPONENT DEFINES=$(GLOBAL_DEFINES) $(PROJECT_DEFINES) $(COMPONENT_CC_DEFINES)
$(call WARNING,LOCAL_MSG1 LOCAL_MSG2)
endif

# When building a sublibrary, options are defined in a sublib.mk file generated during the build
# with the get_options target
-include $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))/sublib_options.mk

# ======================================================================
# KHarper 26/Sep/05
# If the component list libraries as inputs, then if there is a libraries.mk
# in the same directory as the makefile for the component include it.
#
# Sub-makes require the same libraries.mk file to be included.
# ======================================================================
ifeq ($(CALL_FROM_PROCESS),YES)
  -include $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/get_$(COMPONENT_NAME)_link_options.mk
endif
ifdef COMPONENT_SOURCE_LIBRARIES
    LOCAL_FILE:= libraries.mk
    LOCAL_FILE_EXISTS:= $(shell if [ -f $(LOCAL_FILE) ]; then echo exists; fi;)

    ifeq (emake,$(MAKE))
        ifeq ($(LOCAL_FILE_EXISTS),exists)
           $(warning including $(LOCAL_FILE)_emake)
           $(shell sed 's/^LIBRARIES_/export LIBRARIES_/g' < libraries.mk > $(LOCAL_FILE)_emake)
           LOCAL_FILE:=$(LOCAL_FILE)_emake
        endif
    endif
		
    ifeq ($(LOCAL_FILE_EXISTS),exists)
        -include $(LOCAL_FILE)
        MAKEFILES+=$(CURDIR)/$(LOCAL_FILE)
    endif

	# It is possible to override an official library path by setting in the project-specific libraries.mk
	# the variable OVERRIDE_LIBRRAIES_DIR_<lib> to the desired path.
    define overrideLibDir
      override LIBRARIES_DIR_$(1) := $(OVERRIDE_LIBRARIES_DIR_$(1))
    endef
    $(foreach lib,$(strip $(LIBRARIES_SOURCE_LIBRARIES)),$(if $(OVERRIDE_LIBRARIES_DIR_$(lib)),$(eval $(call overrideLibDir,$(lib)))))

	# Until all components use LIBRARIES_DIR_$(COMPONENT_NAME) instead of LIBRARIES_MAKEDIR_$(COMPONENT_NAME)
	# we need to make sure that LIBRARIES_DIR_$(COMPONENT_NAME) is set to the correct value
    define setLibDir
      LIBRARIES_DIR_$(1) ?= $(LIBRARIES_MAKEDIR_$(1))
    endef
    $(foreach lib,$(strip $(LIBRARIES_SOURCE_LIBRARIES)),$(eval $(call setLibDir,$(lib))))

    ifneq ($(COMPONENT_SUBLIB_OPTIONS),)
      COMPONENT_SUBLIB_OPTIONS_$(COMPONENT_NAME):=$(COMPONENT_SUBLIB_OPTIONS)
    endif
    ifneq ($(CALL_FROM_PROCESS),YES)
      ifeq ($(COMPONENT_SUBLIB_OPTIONS_$(COMPONENT_NAME)),NO)
        NDS_LIB_OPTIONS=get_nosublib_options
      else
        NDS_LIB_OPTIONS=get_sublib_options
      endif
      # a library that includes sublibraries, transmits its build options to the sublibraries
      # with the get_sublib_options target
      # The CC Options and Defines must not be added for the parent library itself
      ADD_CC_OPTIONS_$(COMPONENT_NAME):=NO
      -include $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))/get_$(COMPONENT_NAME)_options.mk
    endif
endif

# We only go through this target once during a build
ifeq	(,$(filter $(NDS_LIB_OPTIONS),$(MAKECMDGOALS)))
$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))/get_$(COMPONENT_NAME)_options.mk :
	$(MAKE) -$(CCASE_MAKEFLAGS) -f $(NDS_ROOT)/get_options.mk $(NDS_LIB_OPTIONS) DESTMKFILE="$@"
endif

# We only go through this target once during a link
ifeq	(,$(filter get_link_options,$(MAKECMDGOALS)))
$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/get_$(COMPONENT_NAME)_link_options.mk :
	$(MAKE) -$(CCASE_MAKEFLAGS) -f $(NDS_ROOT)/get_options.mk get_link_options DESTMKFILE="$@"
endif

  
# ======================================================================
# KHarper 23/Sep/05
# This rule re-builds the listed libraries if required.
#
# The variable NDS_TARGET will be set to 'clean' when 'clean' is specified
# as a goal on the command line.
# ======================================================================

.PHONY: $(LIBRARIES_SOURCE_LIBRARIES)
$(LIBRARIES_SOURCE_LIBRARIES):
	@if [ -n "$(OVERRIDE_LIBRARIES_DIR_$@)" ];\
	then\
		echo "    *** OVERRIDEN Target Library = $@ ***";\
	else\
		echo "    *** Target Library = $@ ***";\
	fi
	@if [ -z "$(LIBRARIES_DIR_$@)" ];\
	then\
		echo "ERROR LIBRARIES_DIR_$@ is not defined";\
		exit 1;\
	fi
	$(MAKE) -$(CCASE_MAKEFLAGS) --directory=$(NDS_ROOT)/components/$(LIBRARIES_DIR_$@) $(NDS_TARGET)

# ======================================================================
# KHarper 11/Oct/05
# Clean the libraries
# ======================================================================

.PHONY: clean
clean:: $(LIBRARIES_SOURCE_LIBRARIES)

.PHONY: clean_preprocessed
clean_preprocessed:: $(LIBRARIES_SOURCE_LIBRARIES)

.PHONY: clean_lint
clean_lint:: $(LIBRARIES_SOURCE_LIBRARIES)

# ======================================================================
# Only runs lint, do not perform the build
# ======================================================================

.PHONY: lint_only
lint_only:: $(LIBRARIES_SOURCE_LIBRARIES)

# ======================================================================
# print the build command line
# ======================================================================

.PHONY: print_cmd_line
print_cmd_line:: $(LIBRARIES_SOURCE_LIBRARIES)
