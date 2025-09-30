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
#  File Name    :  platform.mk
#  Type of file :  makefile
#  Description  :  Platform makefile for linux platforms.
##############################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                                     Description
#  ----                                     -----------
#  PLATFORM_IDENTIFIER                      As used in verifier name
#  PLATFORM_BUILD_LIBRARY_FROM_OBJECTS      Function to create a library from a
#                                           list of objects
#  PLATFORM_BUILD_PROCESS_FROM_OBJECTS      Function to create a process from
#                                           a list of objects
#  PLATFORM_CC_BUILD_DEPENDENCY             Function for building a dependency file
#  PLATFORM_CC_BUILD_OBJECT                 Function for compiling object
#                                           archive command
#  PLATFORM_DBG_SUFFIX                      Platform-specific DBG suffix
#  PLATFORM_DEPS_SUFFIX                     Platform-specific dependency suffix
#  PLATFORM_EXE_PREFIX                      Platform-specific executable prefix
#  PLATFORM_EXE_SUFFIX                      Platform-specific executable suffix
#  PLATFORM_LKU_SUFFIX                      Platform-specific LKU suffix
#  PLATFORM_MAP_SUFFIX                      Platform-specific MAP suffix
#  PLATFORM_OBJ_SUFFIX                      Platform-specific object suffix
#  PLATFORM_PROCESS_LIBRARIES
#  PLATFORM_RCU_SUFFIX                      Platform-specific RCU suffix
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                     Description
#  ----                                     -----------
#  COMPONENT_CC_DEFINES                     Component-specific compiler defines
#  COMPONENT_INCLUDE_PATHS                  List of paths to header files
#                                           required by the component
#  COMPONENT_OUTPUT_PATH                    Path to location for build products
#  DAI_ROOT                                 Workspace root
#
#  Variables intended for use only inside this file
#  ------------------------------------------------
#  LOCAL_PLATFORM_AR                        Toolset-specific AR command
#  LOCAL_PLATFORM_AR_FLAGS                  Platform-specific flags for the
#  LOCAL_PLATFORM_AS                        Toolset-specific AS command
#  LOCAL_PLATFORM_CC                        Toolset-specific CC command
#  LOCAL_PLATFORM_CC_DEFINE_FLAGS           Platform-specific compiler define flags
#  LOCAL_PLATFORM_CC_FLAGS                  Platform-specific compiler flags
#  LOCAL_PLATFORM_CPP                       Toolset-specific C++ command
#  LOCAL_PLATFORM_CPP_DEFINE_FLAGS          Platform-specific C++ compiler define flags
#  LOCAL_PLATFORM_CPP_FLAGS                 Platform-specific C++ compiler flags
#  LOCAL_PLATFORM_INCLUDE_PATHS             List of include paths for the compiler
#  LOCAL_PLATFORM_DEP_FLAGS
#  PLATFORM_CC_INCLUDE_PATHS
#  LOCAL_PLATFORM_LD                        Toolset-specific LD command
#  LOCAL_PLATFORM_LPP                       Toolset-specific LD command for C++
#  LOCAL_PLATFORM_LIBRARY_PATHS
#  LOCAL_PLATFORM_OBJ_DEP                   Platform-specific object dependencies
#  LOCAL_PLATFORM_PROCESS_LD_FLAGS          Platform-specific link flags
#  LOCAL_PLATFORM_TOOLSET_LIBRARIES
#  LOCAL_PLATFORM_CC_OPTIONS                Platform specific options which may
#                                           be over-ridden or added to from the
#                                           component level.
##############################################################################

##################################################################
# Platform identifier as used in the name given to the verifier
# Refer to document STA16620
##################################################################

PLATFORM_IDENTIFIER:=

##################################################################
#
# PREFIX and SUFFIX definitions.
# Suffixes (but not prefixes) should be preceded by a . (dot).
#
##################################################################

PLATFORM_OBJ_SUFFIX := .o

PLATFORM_DEPS_SUFFIX := .deps

PLATFORM_EXE_PREFIX :=
PLATFORM_EXE_SUFFIX :=

PLATFORM_MAP_SUFFIX := .map

PLATFORM_PDB_SUFFIX := .

PLATFORM_LIB_PREFIX := lib
PLATFORM_LIB_SUFFIX := .a
PLATFORM_LIB_DYN_SUFFIX := .so



LOCAL_PLATFORM_AS := as
LOCAL_PLATFORM_CC := gcc
LOCAL_PLATFORM_CPP := g++
LOCAL_PLATFORM_AR := ar
LOCAL_PLATFORM_LD := gcc
LOCAL_PLATFORM_LPP := g++

#FILTERED_GCC_OPTIONS=-Werror

PLATFORM_STRIP := strip

COMPILER_VER := $(shell $(LOCAL_PLATFORM_CC) --version | head -1 | awk '{print $$3}')

##################################################################
#
# Component-specific and platform specific include paths.
# There is never a set top box include path for a windows pc build.
#
##################################################################

PLATFORM_CC_INCLUDE_PATHS :=
PLATFORM_CC_INCLUDE_PATHS += $(COMPONENT_INCLUDE_PATHS)
PLATFORM_CC_INCLUDE_PATHS += $(filter-out $(COMPONENT_INCLUDE_PATHS), $(GLOBAL_INCLUDE_PATHS))
PLATFORM_CC_INCLUDE_PATHS += $(LOCAL_PLATFORM_INCLUDE_PATHS)

##################################################################
#
# Put component level defines and platform defines into one variable
# and add the -D switch to each one.
#
##################################################################

LOCAL_PLATFORM_CC_DEFINE_FLAGS :=
LOCAL_PLATFORM_CC_DEFINE_FLAGS += $(DAI_DEFINES:%=-D%)
LOCAL_PLATFORM_CC_DEFINE_FLAGS += $(GLOBAL_DEFINES:%=-D%)
LOCAL_PLATFORM_CC_DEFINE_FLAGS += $(PROJECT_DEFINES:%=-D%)
LOCAL_PLATFORM_CC_DEFINE_FLAGS += $(COMPONENT_CC_DEFINES:%=-D%)
# Define flags are identical for C++ and C builds
LOCAL_PLATFORM_CPP_DEFINE_FLAGS := $(LOCAL_PLATFORM_CC_DEFINE_FLAGS)

##################################################################
#
# C compiler flags specific for this platform.
#
##################################################################

# Options which may be over-ridden are listed here.

LOCAL_PLATFORM_CC_OPTIONS :=

# Options to be over-ridden must be listed BEFORE this point in the makefile.
# This if block allows options listed above to be removed at the component or project level.
LOCAL_MSG:=
LOCAL_MSG1:=
LOCAL_MSG2:=
LOCAL_CC_OPTIONS_REMOVE :=

ifdef PROJECT_CC_OPTIONS_REMOVE
    LOCAL_MSG := $(DAI_BUILD_PROJECT) removes options $(PROJECT_CC_OPTIONS_REMOVE)
    LOCAL_CC_OPTIONS_REMOVE += $(PROJECT_CC_OPTIONS_REMOVE)
endif

ifdef COMPONENT_CC_OPTIONS_REMOVE
    LOCAL_MSG1 := $(COMPONENT_NAME) removes options $(COMPONENT_CC_OPTIONS_REMOVE)
    LOCAL_CC_OPTIONS_REMOVE += $(COMPONENT_CC_OPTIONS_REMOVE)
endif

ifdef LOCAL_CC_OPTIONS_REMOVE
    LOCAL_PLATFORM_CC_OPTIONS := $(filter-out $(LOCAL_CC_OPTIONS_REMOVE),$(LOCAL_PLATFORM_CC_OPTIONS))

    LOCAL_MSG2 := LOCAL_PLATFORM_CC_OPTIONS=$(LOCAL_PLATFORM_CC_OPTIONS)
    $(call WARNING,LOCAL_MSG LOCAL_MSG1 LOCAL_MSG2)
endif


# Options listed after this point cannot be over-ridden.
#
# This if block allows options to be specified in addition to the defaults.
# There is no limit on how many or what options may be added at the component or project level.

LOCAL_MSG :=
LOCAL_MSG1 :=
LOCAL_MSG2 :=
LOCAL_CC_OPTIONS_ADD :=

ifdef PROJECT_CC_OPTIONS_ADD
    LOCAL_MSG := $(DAI_BUILD_PROJECT) adds options $(PROJECT_CC_OPTIONS_ADD)
    LOCAL_CC_OPTIONS_ADD += $(PROJECT_CC_OPTIONS_ADD)
endif

ifdef COMPONENT_CC_OPTIONS_ADD
    LOCAL_MSG1 := $(COMPONENT_NAME) adds options $(COMPONENT_CC_OPTIONS_ADD)
    LOCAL_CC_OPTIONS_ADD += $(COMPONENT_CC_OPTIONS_ADD)
endif

ifdef LOCAL_CC_OPTIONS_ADD
    LOCAL_PLATFORM_CC_OPTIONS := $(LOCAL_CC_OPTIONS_ADD) \
      $(filter-out $(LOCAL_CC_OPTIONS_ADD),$(LOCAL_PLATFORM_CC_OPTIONS))

    LOCAL_MSG2 := LOCAL_PLATFORM_CC_OPTIONS=$(LOCAL_PLATFORM_CC_OPTIONS)
    $(call WARNING,LOCAL_MSG LOCAL_MSG1 LOCAL_MSG2)
endif

#Considering warning as an error by default.
#LOCAL_PLATFORM_CC_FLAGS := $(filter-out $(FILTERED_GCC_OPTIONS), $(LOCAL_PLATFORM_CC_OPTIONS))

LOCAL_PLATFORM_CC_FLAGS :=

ifneq (YES,$(IS_DAI_SDK_OPEN_SOURCE))
    LOCAL_PLATFORM_CC_FLAGS := -Werror
    LOCAL_PLATFORM_CC_FLAGS += -Wshadow
endif

# Always build PC platform with debugging symbols since space overhead is not a problem
LOCAL_PLATFORM_CC_FLAGS += -g

ifeq ($(NDS_GCOV_$(COMPONENT_NAME)),YES)
    # '--coverage' option is synonym for '-fprofile-arcs -ftest-coverage' when compiling
    LOCAL_PLATFORM_CC_FLAGS += --coverage
    # disable optimisation for GCOV regardless for build type
    LOCAL_PLATFORM_CC_FLAGS += -O0
# Compiler flags according to compilation debug level
else ifeq ($(DAI_BUILD_TYPE_$(COMPONENT_NAME)), debug)
    LOCAL_PLATFORM_CC_FLAGS += -O0
else
    ifeq ($(DAI_BUILD_TYPE_$(COMPONENT_NAME)), release_dbg)
        LOCAL_PLATFORM_CC_FLAGS += -Os
    endif
    LOCAL_PLATFORM_CC_FLAGS += -fno-strict-aliasing
endif

ifeq (shared,$(DAI_LIB_TYPE_$(COMPONENT_NAME)))
    LOCAL_PLATFORM_CC_FLAGS += -fpic
endif

ifeq (shared,$(DAI_LINK_TYPE_$(COMPONENT_NAME)))
    LOCAL_PLATFORM_CC_FLAGS += -fpic
endif

# Global compiler flags
LOCAL_PLATFORM_CC_FLAGS += -Wall
LOCAL_PLATFORM_CC_FLAGS += -m32
LOCAL_PLATFORM_CC_FLAGS += -fno-builtin
LOCAL_PLATFORM_CC_FLAGS += -Wno-unused-but-set-variable
LOCAL_PLATFORM_CC_FLAGS += -Wno-maybe-uninitialized
LOCAL_PLATFORM_CC_FLAGS += -DNeedFunctioPrototypes=1
LOCAL_PLATFORM_CC_FLAGS += -Wmissing-prototypes
LOCAL_PLATFORM_CC_FLAGS += -Wpointer-arith
LOCAL_PLATFORM_CC_FLAGS += -Wstrict-prototypes
LOCAL_PLATFORM_CC_FLAGS += -Wmissing-declarations
LOCAL_PLATFORM_CC_FLAGS += $(LOCAL_PLATFORM_CC_DEFINE_FLAGS)
LOCAL_PLATFORM_CC_FLAGS += $(addprefix -I,$(PLATFORM_CC_INCLUDE_PATHS))

##################################################################
#
# C dependency generation flags for the GNU C compiler.
# Platform-independent.
#
##################################################################
LOCAL_PLATFORM_DEP_FLAGS := -g -static
LOCAL_PLATFORM_DEP_FLAGS += $(LOCAL_PLATFORM_CC_DEFINE_FLAGS)
LOCAL_PLATFORM_DEP_FLAGS += $(addprefix -I,$(PLATFORM_CC_INCLUDE_PATHS))


##################################################################
#
# C++ compiler flags specific for this platform.
#
###################################################################

# Options which may be over-ridden are listed here.
LOCAL_PLATFORM_CPP_OPTIONS := -std=c++11

# Options to be over-ridden must be listed BEFORE this point in the makefile.
# This if block allows options listed above to be removed at the component or project level.

LOCAL_MSG :=
LOCAL_MSG1 :=
LOCAL_MSG2 :=
LOCAL_CPP_OPTIONS_REMOVE :=

ifdef PROJECT_CPP_OPTIONS_REMOVE
    LOCAL_MSG := $(DAI_BUILD_PROJECT) removes options $(PROJECT_CPP_OPTIONS_REMOVE)
    LOCAL_CPP_OPTIONS_REMOVE += $(PROJECT_CPP_OPTIONS_REMOVE)
endif

ifdef COMPONENT_CPP_OPTIONS_REMOVE
    LOCAL_MSG1 := $(COMPONENT_NAME) removes options $(COMPONENT_CPP_OPTIONS_REMOVE)
    LOCAL_CPP_OPTIONS_REMOVE += $(COMPONENT_CPP_OPTIONS_REMOVE)
endif

ifdef LOCAL_CPP_OPTIONS_REMOVE
    LOCAL_PLATFORM_CPP_OPTIONS := $(filter-out $(LOCAL_CPP_OPTIONS_REMOVE),$(LOCAL_PLATFORM_CPP_OPTIONS))

    LOCAL_MSG2 := LOCAL_PLATFORM_CPP_OPTIONS=$(LOCAL_PLATFORM_CPP_OPTIONS)
    $(call WARNING,LOCAL_MSG LOCAL_MSG1 LOCAL_MSG2)
endif


# Options listed after this point cannot be over-ridden.
#
# This if block allows options to be specified in addition to the defaults.
# There is no limit on how many or what options may be added at the component or project level.


LOCAL_MSG :=
LOCAL_MSG1 :=
LOCAL_MSG2 :=
LOCAL_CPP_OPTIONS_ADD :=

ifdef PROJECT_CPP_OPTIONS_ADD
    LOCAL_MSG := $(DAI_BUILD_PROJECT) adds options $(PROJECT_CPP_OPTIONS_ADD)
    LOCAL_CPP_OPTIONS_ADD += $(PROJECT_CPP_OPTIONS_ADD)
endif

ifdef COMPONENT_CPP_OPTIONS_ADD
    LOCAL_MSG1 := $(COMPONENT_NAME) adds options $(COMPONENT_CPP_OPTIONS_ADD)
    LOCAL_CPP_OPTIONS_ADD += $(COMPONENT_CPP_OPTIONS_ADD)
endif

ifdef LOCAL_CPP_OPTIONS_ADD
    LOCAL_PLATFORM_CPP_OPTIONS := $(LOCAL_CPP_OPTIONS_ADD) \
      $(filter-out $(LOCAL_CPP_OPTIONS_ADD),$(LOCAL_PLATFORM_CPP_OPTIONS))

    LOCAL_MSG2 :=LOCAL_PLATFORM_CPP_OPTIONS=$(LOCAL_PLATFORM_CPP_OPTIONS)
    $(call WARNING,LOCAL_MSG LOCAL_MSG1 LOCAL_MSG2)
endif

#Considering warning as an error by default.
#LOCAL_PLATFORM_CPP_FLAGS := $(filter-out $(FILTERED_GCC_OPTIONS), $(LOCAL_PLATFORM_CPP_OPTIONS))
LOCAL_PLATFORM_CPP_FLAGS :=


ifneq (YES,$(IS_DAI_SDK_OPEN_SOURCE))
    LOCAL_PLATFORM_CPP_FLAGS := -Werror
    LOCAL_PLATFORM_CPP_FLAGS += -Wshadow
endif

# Always build PC platform with debugging symbols since space overhead is not a problem
LOCAL_PLATFORM_CPP_FLAGS += -g

ifeq ($(NDS_GCOV_$(COMPONENT_NAME)),YES)
    # '--coverage' option is synonym for '-fprofile-arcs -ftest-coverage' when compiling
    LOCAL_PLATFORM_CPP_FLAGS += --coverage
    # disable optimisation for GCOV regardless for build type
    LOCAL_PLATFORM_CPP_FLAGS += -O0
# Compiler flags according to compilation debug level
else ifeq ($(DAI_BUILD_TYPE_$(COMPONENT_NAME)), debug)
    LOCAL_PLATFORM_CPP_FLAGS += -O0
else
    ifeq ($(DAI_BUILD_TYPE_$(COMPONENT_NAME)), release_dbg)
        LOCAL_PLATFORM_CPP_FLAGS += -Os
    endif
    LOCAL_PLATFORM_CPP_FLAGS += -fno-strict-aliasing
endif


# Mandatory compiler flag for compiling shared library
ifeq (shared,$(DAI_LIB_TYPE_$(COMPONENT_NAME)))
    LOCAL_PLATFORM_CPP_FLAGS += -fpic
endif

ifeq (shared, $(DAI_LINK_TYPE_$(COMPONENT_NAME)))
    LOCAL_PLATFORM_CPP_FLAGS += -fpic
endif

# Global compiler flags
LOCAL_PLATFORM_CPP_FLAGS += -Wall
LOCAL_PLATFORM_CPP_FLAGS += -m32
LOCAL_PLATFORM_CPP_FLAGS += -Wno-unused-but-set-variable
LOCAL_PLATFORM_CPP_FLAGS += -Wno-maybe-uninitialized
LOCAL_PLATFORM_CPP_FLAGS += -Wno-write-strings
LOCAL_PLATFORM_CPP_FLAGS += -fpermissive
LOCAL_PLATFORM_CPP_FLAGS += -fno-builtin
LOCAL_PLATFORM_CPP_FLAGS += -DNeedFunctioPrototypes=1
LOCAL_PLATFORM_CPP_FLAGS += -Wpointer-arith
LOCAL_PLATFORM_CPP_FLAGS += $(LOCAL_PLATFORM_CPP_DEFINE_FLAGS)
LOCAL_PLATFORM_CPP_FLAGS += $(addprefix -I,$(PLATFORM_CC_INCLUDE_PATHS))



##################################################################
#
# C++ dependency generation flags for the GNU C compiler.
# Platform-independent.
#
##################################################################
LOCAL_PLATFORM_DEP_CPP_FLAGS := -g -static
LOCAL_PLATFORM_DEP_CPP_FLAGS += $(LOCAL_PLATFORM_CPP_DEFINE_FLAGS)
LOCAL_PLATFORM_DEP_CPP_FLAGS += $(LOCAL_PLATFORM_CPP_OPTIONS)
LOCAL_PLATFORM_DEP_CPP_FLAGS += $(addprefix -I,$(PLATFORM_CC_INCLUDE_PATHS))


##################################################################
#
# Object file builder. Note that objects are output to the build tree.
# For the windows platform, output file name is specified with
# the -Fo option with no space following.
# -c indicates that only a compile (no link) will take place.
#
##################################################################
#
# NOTE: The dependency file is generated before compilation,
# The making of the directory is in the PLATFORM_CC_BUILD_DEPENDENCY
# command above.

define PLATFORM_CC_BUILD_OBJECT
    @echo +++ Message from $(DAI_BUILD_SYSTEM_DIR)/toolchain/$(DAI_PLATFORM)/platform.mk - Creating object $@, LOCAL_PLATFORM_CC_FLAGS is $(LOCAL_PLATFORM_CC_FLAGS)
    $(CCACHE_DETAILS) $(LOCAL_PLATFORM_CC) $(LOCAL_PLATFORM_CC_FLAGS) $(COMMON_CC_FLAGS) -c $< -o $@
endef


define PLATFORM_CPP_BUILD_OBJECT
    @echo +++ Message from $(DAI_BUILD_SYSTEM_DIR)/toolchain/$(DAI_PLATFORM)/platform.mk - Creating C++ object $@
    $(CCACHE_DETAILS) $(LOCAL_PLATFORM_CPP) $(LOCAL_PLATFORM_CPP_FLAGS) $(COMMON_CC_FLAGS) -c $< -o $@
endef


##################################################################
#
# Library builder. Output is placed in the build tree and is
# built from the prerequisites (object files in this case)
# which are passed from common.mk.
#
##################################################################
# Set platform specific archive flags.
LOCAL_PLATFORM_AR_FLAGS :=rvcs

define PLATFORM_BUILD_LIBRARY_FROM_OBJECTS
    @echo +++ Message from $(DAI_BUILD_SYSTEM_DIR)/toolchain/$(DAI_PLATFORM)/platform.mk - Creating library $@
    $(LOCAL_PLATFORM_AR) $(LOCAL_PLATFORM_AR_FLAGS) $@ $(filter %.o, $^)
    @for lib in $(filter %.a, $^); \
      do \
      prefix=`expr $$prefix + 1`; \
      cd $$(dirname $@); \
      mkdir nds_tmp_$$prefix; \
      ( cd nds_tmp_$$prefix; \
      $(LOCAL_PLATFORM_AR) -vx $$lib; \
      ); \
    done
    @echo prefix $$prefix
    @if [ -d "`dirname $@`/nds_tmp_1" ]; then \
      cd $$(dirname $@) && list_o=`find nds_tmp_* -name "*.o" -o -name "*.ao"`;\
      $(LOCAL_PLATFORM_AR) -qsv  $@ $$list_o && rm -rf nds_tmp_*;\
    fi
endef

# Set libraries required by tools.
LOCAL_PLATFORM_TOOLSET_LIBRARIES := -lpthread -lrt -lstdc++

LOCAL_PLATFORM_PROCESS_LD_FLAGS :=
LOCAL_PLATFORM_PROCESS_LD_FLAGS += $(LOCAL_PLATFORM_TOOLSET_LIBRARIES)
LOCAL_PLATFORM_PROCESS_LD_FLAGS += -m32

ifeq ($(NDS_GCOV_$(COMPONENT_NAME)),YES)
    # '--coverage' option is synonym for '-lgcov' when linking
    LOCAL_PLATFORM_PROCESS_LD_FLAGS += --coverage
endif

define PLATFORM_BUILD_PROCESS_FROM_OBJECTS
    @echo +++ Message from $(DAI_BUILD_SYSTEM_DIR)/toolchain/$(DAI_PLATFORM)/platform.mk - Linking Process $@
    $(LOCAL_PLATFORM_LD) -Xlinker -Map -Xlinker $@.map -Xlinker --start-group `echo $^` $(LOCAL_PLATFORM_PROCESS_LD_FLAGS) -Xlinker --end-group -o $@
endef


