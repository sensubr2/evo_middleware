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
#  File Name    :  platform.mk
#  Type of file :  makefile
#  Description  :  Platform makefile for linux platforms.
##############################################################################
#
#  Modification History
#  --------------------
#
#  $Revision: 1.11 $$Author: ttsuriel $$Date: 2013/05/01
#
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
#  NDS_ROOT                                 Workspace root
#  STB_CDI_IOCTL_DEF                        CDI ioctl definitions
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

ifeq ($(NDS_PLATFORM_ENDIAN), LittleEndian)
    LOCAL_PLATFORM_ENDIAN := LITTLE
else
    ifeq ($(NDS_PLATFORM_ENDIAN), BigEndian)
        LOCAL_PLATFORM_ENDIAN := BIG
    else
        $(error NDS_PLATFORM_ENDIAN must be set to LittleEndian or BigEndian)
    endif
endif

##################################################################
#
# Toolset Commands.
#
##################################################################

LOCAL_PLATFORM_AS := $(COMPILER_ROOT)/bin/$(COMPILER_PREFIX)-as
LOCAL_PLATFORM_CC := $(COMPILER_ROOT)/bin/$(COMPILER_PREFIX)-gcc
LOCAL_PLATFORM_CPP := $(COMPILER_ROOT)/bin/$(COMPILER_PREFIX)-g++
LOCAL_PLATFORM_AR := $(COMPILER_ROOT)/bin/$(COMPILER_PREFIX)-ar
LOCAL_PLATFORM_LD := $(COMPILER_ROOT)/bin/$(COMPILER_PREFIX)-gcc
LOCAL_PLATFORM_LPP := $(COMPILER_ROOT)/bin/$(COMPILER_PREFIX)-g++

PLATFORM_STRIP := $(COMPILER_ROOT)/bin/$(COMPILER_PREFIX)-strip

COMPILER_VER := $(shell $(LOCAL_PLATFORM_CC) --version | head -1 | awk '{print $$3}')

##################################################################
#
# Component-specific and platform specific include paths.
# There is never a set top box include path for a windows pc build.
#
##################################################################

LOCAL_PLATFORM_CDI_INCLUDE := $(PLATFORM_ROOT)/inc/CDI_INC/include
LOCAL_PLATFORM_INCLUDE_PATHS := $(COMPILER_ROOT)/nds/inc
LOCAL_PLATFORM_INCLUDE_PATHS += $(PLATFORM_ROOT)/inc
LOCAL_PLATFORM_INCLUDE_PATHS += $(PLATFORM_ROOT)/inc/nds
# For EGL support
# LOCAL_PLATFORM_INCLUDE_PATHS += $(PLATFORM_ROOT)/inc/KHRONOS 

PLATFORM_CC_INCLUDE_PATHS :=
PLATFORM_CC_INCLUDE_PATHS += $(COMPONENT_INCLUDE_PATHS)
PLATFORM_CC_INCLUDE_PATHS += $(filter-out $(COMPONENT_INCLUDE_PATHS), $(GLOBAL_INCLUDE_PATHS))
PLATFORM_CC_INCLUDE_PATHS += $(LOCAL_PLATFORM_CDI_INCLUDE)
PLATFORM_CC_INCLUDE_PATHS += $(LOCAL_PLATFORM_INCLUDE_PATHS)

##################################################################
#
# Platform specific library paths for libraries and processes.
# Not mandatory. might be needed by some platforms.
# 
##################################################################

# LOCAL_PLATFORM_LIBRARY_PATHS := $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/lib
# LOCAL_PLATFORM_LIBRARY_PATHS := -L$(PLATFORM_ROOT)/$(NDS_PLATFORM_ENDIAN)/$(NDS_OS_BUILD_TYPE)/lib

##################################################################
#
# Put component level defines and platform defines into one variable
# and add the -D switch to each one.
#
##################################################################

STB_CDI_IOCTL_DEF:=$(PLATFORM_ROOT)/inc/ioctl_magic.h

LOCAL_PLATFORM_CC_DEFINE_FLAGS :=
LOCAL_PLATFORM_CC_DEFINE_FLAGS += $(NDS_DEFINES:%=-D%)
LOCAL_PLATFORM_CC_DEFINE_FLAGS += $(GLOBAL_DEFINES:%=-D%)
LOCAL_PLATFORM_CC_DEFINE_FLAGS += $(PROJECT_DEFINES:%=-D%)
LOCAL_PLATFORM_CC_DEFINE_FLAGS += $(COMPONENT_CC_DEFINES:%=-D%)
LOCAL_PLATFORM_CC_DEFINE_FLAGS += -DCDI_IOCTL_DEFINITIONS=\"$(STB_CDI_IOCTL_DEF)\"
LOCAL_PLATFORM_CC_DEFINE_FLAGS += -DCDI
LOCAL_PLATFORM_CC_DEFINE_FLAGS += -DIS_$(LOCAL_PLATFORM_ENDIAN)_ENDIAN
LOCAL_PLATFORM_CC_DEFINE_FLAGS += -D__$(LOCAL_PLATFORM_ENDIAN)_ENDIAN
LOCAL_PLATFORM_CC_DEFINE_FLAGS += -D_XOPEN_SOURCE=600
LOCAL_PLATFORM_CC_DEFINE_FLAGS += -D_GNU_SOURCE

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
    LOCAL_MSG := $(NDS_BUILD_PROJECT) removes options $(PROJECT_CC_OPTIONS_REMOVE)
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

# This if block allows options to be specified in addition to the defaults.
# There is no limit on how many or what options may be added at the component or project level.
LOCAL_MSG :=
LOCAL_MSG1 :=
LOCAL_MSG2 :=
LOCAL_CC_OPTIONS_ADD :=

ifdef PROJECT_CC_OPTIONS_ADD
    LOCAL_MSG := $(NDS_BUILD_PROJECT) adds options $(PROJECT_CC_OPTIONS_ADD)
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

LOCAL_PLATFORM_CC_FLAGS := $(LOCAL_PLATFORM_CC_OPTIONS)

# Compiler flags according to compilation debug level
ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
    LOCAL_PLATFORM_CC_FLAGS += -O0 -g
else
    ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), release_dbg)
        LOCAL_PLATFORM_CC_FLAGS += -g -Os
    else    
        ifneq ($(NDS_GCOV_$(COMPONENT_NAME)), YES)
            LOCAL_PLATFORM_CC_FLAGS += -Os
        endif
    endif
    LOCAL_PLATFORM_CC_FLAGS += -fno-strict-aliasing
endif

# Mandatory compiler flag for compiling shared library
ifeq (shared,$(NDS_LIB_TYPE_$(COMPONENT_NAME)))
    LOCAL_PLATFORM_CC_FLAGS += -fpic
endif

ifeq (shared,$(NDS_LINK_TYPE_$(COMPONENT_NAME)))
    LOCAL_PLATFORM_CC_FLAGS += -fpic
endif

# Global compiler flags
LOCAL_PLATFORM_CC_FLAGS += -Wall
LOCAL_PLATFORM_CC_FLAGS += -fno-builtin
LOCAL_PLATFORM_CC_FLAGS += -DNeedFunctioPrototypes=1
LOCAL_PLATFORM_CC_FLAGS += -Wmissing-prototypes
LOCAL_PLATFORM_CC_FLAGS += -Wshadow
LOCAL_PLATFORM_CC_FLAGS += -Wpointer-arith
LOCAL_PLATFORM_CC_FLAGS += -Wstrict-prototypes
LOCAL_PLATFORM_CC_FLAGS += -Wmissing-declarations
LOCAL_PLATFORM_CC_FLAGS += $(LOCAL_PLATFORM_CC_DEFINE_FLAGS)
LOCAL_PLATFORM_CC_FLAGS += $(addprefix -I,$(PLATFORM_CC_INCLUDE_PATHS))

# Un-comment only if needed for this platform
# LOCAL_PLATFORM_CC_FLAGS += -include $(COMPILER_ROOT)/nds/inc/clocks.h

# GCOV options
ifeq ($(NDS_GCOV_$(COMPONENT_NAME)), YES)
    ifneq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), release)
        ifneq (,$(findstring diag_, $(COMPONENT_NAME)))
            PLATFORM_GCOV_CC_FLAGS := -ftest-coverage -fprofile-arcs
        else
            PLATFORM_GCOV_CC_FLAGS := -ftest-coverage -fprofile-arcs -DDIAG_USE_PRINTF
        endif
    else
        PLATFORM_GCOV_CC_FLAGS := -ftest-coverage -fprofile-arcs
    endif
endif

# OPROF options
ifeq ($(NDS_OPROF_$(COMPONENT_NAME)), YES)
    PLATFORM_OPROF_CC_FLAGS := -finstrument-functions -g
endif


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
##################################################################

# Options which may be over-ridden are listed here.
LOCAL_PLATFORM_CPP_OPTIONS := 

# Options to be over-ridden must be listed BEFORE this point in the makefile.
# This if block allows options listed above to be removed at the component or project level.
LOCAL_MSG :=
LOCAL_MSG1 :=
LOCAL_MSG2 :=

ifdef PROJECT_CPP_OPTIONS_REMOVE
    LOCAL_MSG := $(NDS_BUILD_PROJECT) removes options $(PROJECT_CPP_OPTIONS_REMOVE)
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

# This if block allows options to be specified in addition to the defaults.
# There is no limit on how many or what options may be added at the component or project level.
LOCAL_MSG :=
LOCAL_MSG1 :=
LOCAL_MSG2 :=
LOCAL_CPP_OPTIONS_ADD :=

ifdef PROJECT_CPP_OPTIONS_ADD
    LOCAL_MSG := $(NDS_BUILD_PROJECT) adds options $(PROJECT_CPP_OPTIONS_ADD)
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

LOCAL_PLATFORM_CPP_FLAGS := $(LOCAL_PLATFORM_CPP_OPTIONS)

# Compiler flags according to compilation debug level
ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
    LOCAL_PLATFORM_CPP_FLAGS += -O0 -g
else
    ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), release_dbg)
        LOCAL_PLATFORM_CPP_FLAGS += -g -Os
    else
        ifneq ($(NDS_GCOV_$(COMPONENT_NAME)), YES)
            LOCAL_PLATFORM_CPP_FLAGS += -Os
        endif
    endif
    LOCAL_PLATFORM_CPP_FLAGS += -fno-strict-aliasing
endif

# Mandatory compiler flag for compiling shared library
ifeq (shared,$(NDS_LIB_TYPE_$(COMPONENT_NAME)))
    LOCAL_PLATFORM_CPP_FLAGS += -fpic
endif

ifeq (shared, $(NDS_LINK_TYPE_$(COMPONENT_NAME)))
    LOCAL_PLATFORM_CPP_FLAGS += -fpic
endif

# Global compiler flags
LOCAL_PLATFORM_CPP_FLAGS += -Wall
LOCAL_PLATFORM_CPP_FLAGS += -fno-builtin
LOCAL_PLATFORM_CPP_FLAGS += -DNeedFunctioPrototypes=1
LOCAL_PLATFORM_CPP_FLAGS += -Wshadow
LOCAL_PLATFORM_CPP_FLAGS += -Wpointer-arith
LOCAL_PLATFORM_CPP_FLAGS += $(LOCAL_PLATFORM_CPP_DEFINE_FLAGS)
LOCAL_PLATFORM_CPP_FLAGS += $(addprefix -I,$(PLATFORM_CC_INCLUDE_PATHS))

# Un-comment only if needed for this platform
# LOCAL_PLATFORM_CPP_FLAGS += -include $(COMPILER_ROOT)/nds/inc/clocks.h

##################################################################
#
# C++ dependency generation flags for the GNU C compiler.
# Platform-independent.
#
##################################################################


LOCAL_PLATFORM_DEP_CPP_FLAGS := -g -static
LOCAL_PLATFORM_DEP_CPP_FLAGS += $(LOCAL_PLATFORM_CPP_DEFINE_FLAGS)
LOCAL_PLATFORM_DEP_CPP_FLAGS += $(addprefix -I,$(PLATFORM_CC_INCLUDE_PATHS))

##################################################################
#
# Dependency builder.Notice that the generated dependency file
# is placed in the build tree.
# gcc is used to build dependencies using the MM option.
# The MT option specifies the name of dependent file.
# Dependency generation works in the same way on all platforms.
#
##################################################################

define PLATFORM_CC_BUILD_DEPENDENCY
	@$(COMMANDS_MKDIR_EX) $(dir $@)
	@echo +++ Message from $(NDS_PLATFORM)/platform.mk - building dependencies for $@
	$(LOCAL_PLATFORM_CC) -MM $(LOCAL_PLATFORM_DEP_FLAGS) -MT $@ $< -o $(@:$(PLATFORM_OBJ_SUFFIX)=$(PLATFORM_DEPS_SUFFIX))
endef

define PLATFORM_CPP_BUILD_DEPENDENCY
	@$(COMMANDS_MKDIR_EX) $(dir $@)
	@echo +++ Message from $(NDS_PLATFORM)/platform.mk - building dependencies for $@
	$(LOCAL_PLATFORM_CPP) -MM $(LOCAL_PLATFORM_DEP_CPP_FLAGS) -MT $@ $< -o $(@:$(PLATFORM_OBJ_SUFFIX)=$(PLATFORM_DEPS_SUFFIX))
endef

##################################################################
#
# Object file builder. Note that objects are output to the build tree.
# For the windows platform, output file name is specified with
# the -Fo option with no space following.
# -c indicates that only a compile (no link) will take place.
#
##################################################################

# NOTE: The dependency file is generated before compilation,
# The making of the directory is in the PLATFORM_CC_BUILD_DEPENDENCY
# command above.


define PLATFORM_CC_BUILD_OBJECT
    @echo +++ Message from $(NDS_PLATFORM)/platform.mk - Creating object $@
    $(LOCAL_PLATFORM_CC) $(LOCAL_PLATFORM_CC_FLAGS) $(COMMON_CC_FLAGS) -c $< -o $@
endef

define PLATFORM_CPP_BUILD_OBJECT
    @echo +++ Message from $(NDS_PLATFORM)/platform.mk - Creating object $@
    $(LOCAL_PLATFORM_CPP) $(LOCAL_PLATFORM_CPP_FLAGS) $(COMMON_CC_FLAGS) -c $< -o $@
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
    @echo +++ Message from $(NDS_PLATFORM)/platform.mk - Creating library $@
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

##################################################################
#
# Process linker.
#
##################################################################

# Set platform libraries. PLATFORM_PROCESS_LIBRARIES must be an
# absolute path since it is also used as a prerequisite in process.mk.

DYN:=
# If your platform has two copies of the following PLATFORM_PROCESS_LIBRARIES, please uncomment the following lines
# ifeq (shared,$(NDS_LINK_TYPE_$(COMPONENT_NAME)))
    # ifeq (YES,$(CALL_FROM_PROCESS))
        # DYN:=dynamic
    # endif
# endif

# Uncomment the following lines if those libraries are needed when building this platform
PLATFORM_PROCESS_LIBRARIES :=
# PLATFORM_PROCESS_LIBRARIES += $(COMPILER_ROOT)/nds/lib/$(NDS_PLATFORM_ENDIAN)/$(DYN)/libposix_spawn.a
# PLATFORM_PROCESS_LIBRARIES += $(COMPILER_ROOT)/nds/lib/$(NDS_PLATFORM_ENDIAN)/$(DYN)/libclocks.a
# PLATFORM_PROCESS_LIBRARIES += $(COMPILER_ROOT)/nds/lib/$(NDS_PLATFORM_ENDIAN)/$(DYN)/libshmem.a

# Set libraries required by tools.
# For example: LOCAL_PLATFORM_TOOLSET_LIBRARIES := -lm -lpthread -lrt
LOCAL_PLATFORM_TOOLSET_LIBRARIES := 

# Build a list of source libraries to link in.

# Set link flags. PLATFORM_PROCESS_LIBRARIES does not need to be
# included because it is passed in as a prerequisite from process.mk.

LOCAL_PLATFORM_PROCESS_LD_FLAGS :=
LOCAL_PLATFORM_PROCESS_LD_FLAGS := $(LOCAL_PLATFORM_LIBRARY_PATHS)
LOCAL_PLATFORM_PROCESS_LD_FLAGS += $(LOCAL_PLATFORM_TOOLSET_LIBRARIES)
LOCAL_PLATFORM_PROCESS_LD_FLAGS += -Wl,-rpath-link=$(COMPILER_ROOT)/$(COMPILER_PREFIX)/lib

# The absolute path where the platform libraries are located 
LOCAL_PLATFORM_PROCESS_LIBRARY_PATH := $(PLATFORM_ROOT)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_DEFAULT)/lib/
LOCAL_PLATFORM_PROCESS_LD_FLAGS += -Wl,-rpath-link=$(LOCAL_PLATFORM_PROCESS_LIBRARY_PATH) -L$(LOCAL_PLATFORM_PROCESS_LIBRARY_PATH)

# Options to be over-ridden must be listed BEFORE this point in the makefile.
# This if block allows options listed above to be removed at the component or project level.
LOCAL_MSG :=
LOCAL_MSG1 :=
LOCAL_MSG2 :=
ifdef PROJECT_PROCESS_OPTIONS_REMOVE
    LOCAL_MSG := $(NDS_BUILD_PROJECT) removes options $(PROJECT_PROCESS_OPTIONS_REMOVE)
    LOCAL_PROCESS_OPTIONS_REMOVE += $(PROJECT_PROCESS_OPTIONS_REMOVE)
endif

ifdef COMPONENT_PROCESS_OPTIONS_REMOVE
    LOCAL_MSG1 := $(COMPONENT_NAME) removes options $(COMPONENT_PROCESS_OPTIONS_REMOVE)
    LOCAL_PROCESS_OPTIONS_REMOVE += $(COMPONENT_PROCESS_OPTIONS_REMOVE)
endif

ifdef LOCAL_PROCESS_OPTIONS_REMOVE
    LOCAL_PLATFORM_PROCESS_LD_FLAGS := $(filter-out $(LOCAL_PROCESS_OPTIONS_REMOVE),$(LOCAL_PLATFORM_PROCESS_LD_FLAGS))

    LOCAL_MSG2:=LOCAL_PLATFORM_PROCESS_LD_FLAGS=$(LOCAL_PLATFORM_PROCESS_LD_FLAGS)
    $(call WARNING,LOCAL_MSG LOCAL_MSG1 LOCAL_MSG2)
endif

# This if block allows options to be specified in addition to the defaults.
# There is no limit on how many or what options may be added at the component or project level.
LOCAL_MSG :=
LOCAL_MSG1 :=
LOCAL_MSG2 :=
LOCAL_PROCESS_OPTIONS_ADD :=

ifdef PROJECT_PROCESS_OPTIONS_ADD
    LOCAL_MSG := $(NDS_BUILD_PROJECT) adds options $(PROJECT_PROCESS_OPTIONS_ADD)
    LOCAL_PROCESS_OPTIONS_ADD += $(PROJECT_PROCESS_OPTIONS_ADD)
endif

ifdef COMPONENT_PROCESS_OPTIONS_ADD
    LOCAL_MSG1 := $(COMPONENT_NAME) adds options $(COMPONENT_PROCESS_OPTIONS_ADD)
    LOCAL_PROCESS_OPTIONS_ADD += $(COMPONENT_PROCESS_OPTIONS_ADD)
endif

ifdef LOCAL_PROCESS_OPTIONS_ADD
    LOCAL_PLATFORM_PROCESS_LD_FLAGS := $(LOCAL_PROCESS_OPTIONS_ADD) \
      $(filter-out $(LOCAL_PROCESS_OPTIONS_ADD),$(LOCAL_PLATFORM_PROCESS_LD_FLAGS))

    LOCAL_MSG2 := LOCAL_PLATFORM_PROCESS_LD_FLAGS=$(LOCAL_PLATFORM_PROCESS_LD_FLAGS)
    $(call WARNING,LOCAL_MSG LOCAL_MSG1 LOCAL_MSG2)
endif

##################################################################
#
# Link objects and source libraries into an executable process.
# Output goes to build tree. Prerequisites (libraries and object
# files in this case) are passed in from common.mk.
#
##################################################################

# Maintenance note:
# The libraries passed from process.mk are in "$^"

ifeq (YES,$(NDS_USE_CPP))
  #Only link C++ libraries statically, not whole process
  ifeq (shared,$(NDS_LINK_TYPE_$(COMPONENT_NAME)))
    LOCAL_PLATFORM_PROCESS_LD_FLAGS += -lstdc++
  else
    LOCAL_PLATFORM_PROCESS_LD_FLAGS += $(COMPILER_ROOT)/$(COMPILER_PREFIX)/lib/libstdc++.a
  endif
endif

ifeq (shared,$(NDS_LINK_TYPE_$(COMPONENT_NAME)))
  ifeq (YES,$(CALL_FROM_PROCESS))
    LOCAL_PLATFORM_SHARED_LIB_OPTIONS := -Wl,-ldl,-z,defs
  else
    LOCAL_PLATFORM_SHARED_LIB_OPTIONS :=
    LOCAL_PLATFORM_PROCESS_LD_FLAGS :=
  endif
endif

define PLATFORM_BUILD_DYN_LIBRARY_FROM_OBJECTS
    @echo +++ Message from $(NDS_PLATFORM)/platform.mk Linking shared library $@
    @rm -rf `dirname $@`/list_object
    @for obj in $(filter %.o, $^);\
      do\
        echo $$obj >> `dirname $@`/list_object;\
      done
    @for lib in $(filter %.a, $^); \
      do \
      prefix=`expr $$prefix + 1`; \
      mkdir $$(dirname $@)/nds_tmp_$$prefix; \
      ( cd $$(dirname $@)/nds_tmp_$$prefix; \
      $(LOCAL_PLATFORM_AR) -vx $$lib; \
      ); \
    done
    @if [ -d "`dirname $@`/nds_tmp_1" ]; then \
      list_a=`find $$(dirname $@)/nds_tmp_* -name "*.o" -o -name "*.ao"`;\
      echo $$list_a >> `dirname $@`/list_object;\
    fi
    @if [ "X$(NDS_USE_CPP)" == "XYES" ]; then \
      $(LOCAL_PLATFORM_CPP) -shared $(LOCAL_PLATFORM_SHARED_LIB_OPTIONS) $(LOCAL_PLATFORM_PROCESS_LD_FLAGS) @`dirname $@`/list_object -o $@ && rm -rf `dirname $@`/nds_tmp_*;\
    else\
      $(LOCAL_PLATFORM_CC) -shared $(LOCAL_PLATFORM_SHARED_LIB_OPTIONS) $(LOCAL_PLATFORM_PROCESS_LD_FLAGS) @`dirname $@`/list_object -o $@ && rm -rf `dirname $@`/nds_tmp_*;\
    fi
endef

define PLATFORM_BUILD_PROCESS_FROM_OBJECTS
    @echo +++ Message from $(NDS_PLATFORM)/platform.mk Linking Process $@ 
    $(LOCAL_PLATFORM_LD) -Xlinker -Map -Xlinker $@.map -Xlinker --start-group $^ $(LOCAL_PLATFORM_PROCESS_LD_FLAGS) $(PROCESS_PROCESS_OPTIONS_ADD) -Xlinker --end-group -o $@
endef

##################################################################
# End of File.
##################################################################

