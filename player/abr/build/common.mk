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
#  File Name    :  common.mk
#  Type of file :  makefile
#  Description  :  makefile common to building all processes and libraries.
#
##############################################################################
#
#  Modification History
#  --------------------
#  KHarper 13/Oct/05	An unusual request to treat files with an extension
#                       'C' the same as extension 'c'. Normally, the
#                       'C' extension indicates a c++ file.
#
# $Revision: 1.9 $$Author: keithharper $$Date: 2005/10/17 15:20:01 $pthomas_BUILD_TOOLS_MAIN_diaghook
#
##############################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMMON_C_DEPENDENCIES                List of common C dependencies
#  COMMON_C_OBJECTS                     List of common C objects
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                             Description
#  ----                             -----------
#  COMMANDS_MKDIR_EX                NDS implementation of mkdir -p shell command
#  COMMANDS_RM                      NDS implementation of rm shell command
#  COMMANDS_RMDIR                   NDS implementation of rmdir shell command    
#
#  COMPONENT_TREAT_C_EXTENSION_AS_c Defined if the component makefile
#                                   has source files with the
#                                   extension '.C' which are to be
#                                   handled the same as '.c' files.
#  COMPONENT_C_FILES                List of ".c" files to be compiled in the build
#
#  NDS_BUILD_ROOT                   Root of build directory
#  NDS_PLATFORM                     Name of platform
#  NDS_ROOT                         Root directory
#  NDS_STB                          Name of STB
#
#  PLATFORM_CC_BUILD_DEPENDENCY     Function to build dependency
#  PLATFORM_CC_BUILD_OBJECT         Fucntion to build object
#  PLATFORM_DEPS_SUFFIX             Platform-specific dependency suffix
#  PLATFORM_LIB_SUFFIX              Platform-specific library suffix
#  PLATFORM_OBJ_SUFFIX              Platform-specific object suffix
#  STB_CDI_IOCTL_DEF                Location of the file(s) for CDI IOCTL definitions
#
##############################################################################
##################################################################
#
# Check that required input variables have been set.
#
##################################################################

#$(warning ->common.mk)

# KHarper 13/Oct/05
# Please note that there may be no source files to compile
#

ifeq (,$(NDS_BUILD_ROOT))
    $(error ERROR: NDS_BUILD_ROOT not defined.)
endif

ifeq (,$(NDS_BUILD_TYPE_$(COMPONENT_NAME)))
    $(error ERROR: NDS_BUILD_TYPE_$(COMPONENT_NAME) not defined.)
endif
ifneq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
  ifneq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), release)
    ifneq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), release_dbg)
      ifneq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), symbolic)
        $(error ERROR :: NDS_BUILD_TYPE must be debug, release, release_dbg or symbolic.)
      endif
    endif
  endif
endif

ifeq (,$(NDS_ROOT))
    $(error ERROR: NDS_ROOT not defined.)
endif

ifeq (,$(strip $(COMPONENT_C_FILES)))
    LOCAL_MSG:= COMPONENT_C_FILES not defined
    $(call WARNING,LOCAL_MSG)
endif

ifeq (,$(NDS_PLATFORM))
    $(error ERROR: NDS_PLATFORM not defined.)
endif

ifeq (,$(NDS_BUILD_PROJECT))
    $(error ERROR: NDS_BUILD_PROJECT not defined.)
endif

##################################################################
#
# Empty all targets.
#
##################################################################
all::

rebuild:: clean all

check::

clean::

clobber::

create_output_repository::

create_filesystem::

install:: all

link_include::

print_cmd_line:: print_lint

link_only::

##################################################################
#
# Clear the suffix database completely.
# Suffixes are defined in the platform makefile.
#
##################################################################

.SUFFIXES:

##################################################################
#
# Choose the correct SIM depending on the project.
# All projects should use "SIM_USE_CLASSIC_OPTIMISED" as defined in 
# NDS_MW_PROJECT.
# A WARNING will be displayed if it does not
#
##################################################################
# Case where NDS_MW_PROJECT is not used
ifeq (,$(NDS_USE_SIM_CO))
  ifneq (YES,$(NDS_USE_SIM_SQL))
    ifeq ($(NDS_PROFILE), DVB)
      ifeq (,$(FUSION_PROFILE_DEFINES))
        LOCAL_MSG:= PLEASE, USE THE APPROPRIATE NDS_MW_PROJECT
        LOCAL_MSG2:= Switch between SIM and SIM_CO will be done automatically
        LOCAL_MSG3:= if SIM_USE_CLASSIC_OPTIMISED is defined in FUSION_PROFILE_DEFINES
        $(call WARNING, LOCAL_MSG LOCAL_MSG2 LOCAL_MSG3)
        NDS_USE_SIM_CO:=YES
      endif
    endif
  else
    LOCAL_MSG:= PLEASE, USE THE APPROPRIATE NDS_MW_PROJECT
    LOCAL_MSG2:= Switch between SIM and SIM_CO will be done automatically
    LOCAL_MSG3:= if SIM_USE_CLASSIC_OPTIMISED is defined in FUSION_PROFILE_DEFINES
    $(call WARNING, LOCAL_MSG LOCAL_MSG2 LOCAL_MSG3)
  endif
endif

# Nominal case
ifeq (SIM_USE_CLASSIC_OPTIMISED, $(filter SIM_USE_CLASSIC_OPTIMISED, $(FUSION_PROFILE_DEFINES)))
  NDS_USE_SIM_CO:= YES
endif

ifeq (YES,$(NDS_USE_SIM_CO))
  COMPONENT_INCLUDE_PATHS_1 := $(COMPONENT_INCLUDE_PATHS:%/sim/inc=%/sim_co/inc)
  COMPONENT_INCLUDE_PATHS_2 := $(COMPONENT_INCLUDE_PATHS_1:%/sim/inc/=%/sim_co/inc/)
  COMPONENT_INCLUDE_PATHS_3 := $(COMPONENT_INCLUDE_PATHS_2:$(COMPONENTS_DIR)/information_services/sim/%=$(COMPONENTS_DIR)/information_services/sim_co/%)
  COMPONENT_INCLUDE_PATHS := $(COMPONENT_INCLUDE_PATHS_3)
endif



##################################################################
#
# Check inconsistencies in DEFINES
#
##################################################################
TMP_DEFINES := $(GLOBAL_DEFINES)
TMP_DEFINES += $(PROJECT_DEFINES)
TMP_DEFINES += $(COMPONENT_CC_DEFINES)
TMP_INCONSISTENT_DEF :=

# Check for the exact string DEBUG, RELEASE and RELEASE_DBG
# They can't be defined at the same time
ifneq (,$(filter DEBUG, $(TMP_DEFINES)))
  ifneq (,$(filter RELEASE, $(TMP_DEFINES)))
    TMP_INCONSISTENT_DEF := YES
  else	
    ifneq (,$(filter RELEASE_DBG, $(TMP_DEFINES)))
      TMP_INCONSISTENT_DEF := YES
    endif
  endif
else
  ifneq (,$(filter RELEASE, $(TMP_DEFINES)))
    ifneq (,$(filter RELEASE_DBG, $(TMP_DEFINES)))
      TMP_INCONSISTENT_DEF := YES
    endif
  endif
endif

ifneq (,$(findstring DIAG_DEBUG, $(TMP_DEFINES)))
  ifneq (,$(findstring DIAG_RELEASE, $(TMP_DEFINES)))
    TMP_INCONSISTENT_DEF := YES
  else	
    ifneq (,$(filter RELEASE, $(TMP_DEFINES)))
      TMP_INCONSISTENT_DEF := YES
    else
      ifneq (,$(filter RELEASE_DBG, $(TMP_DEFINES)))
        ifneq (YES,$(DIAG_ENABLE_ALL_LEVELS))
          TMP_INCONSISTENT_DEF := YES
        endif
      endif
    endif
  endif
else
  ifneq (,$(findstring DIAG_RELEASE, $(TMP_DEFINES)))
    ifneq (,$(filter DEBUG, $(TMP_DEFINES)))
      TMP_INCONSISTENT_DEF := YES
    endif
  endif
endif

ifeq (YES,$(TMP_INCONSISTENT_DEF))
    LOCAL_MSG:= Inconsistency in DEFINES: ***GLOBAL_DEFINES=$(GLOBAL_DEFINES) ***PROJECT_DEFINES=$(PROJECT_DEFINES) ***COMPONENT_CC_DEFINES=$(COMPONENT_CC_DEFINES)
    ifeq (NO,$(NDS_CHECK_DEF))
      $(call WARNING, LOCAL_MSG)
    else
      $(error ERROR: $(LOCAL_MSG))
    endif
endif

##################################################################
#
# Public header files are all available in a single repository 
# to avoid "long path" build issues
#
##################################################################
ifeq (YES,$(NDS_USE_SHORT_INCLUDE_PATH))
  LOCAL_PUBLIC_HEADER_PATH:=$(shell find $(NDS_ROOT)/components -maxdepth 3 -name inc)

  COMPONENT_INCLUDE_PATHS:=$(filter-out $(LOCAL_PUBLIC_HEADER_PATH),$(COMPONENT_INCLUDE_PATHS))
  COMPONENT_INCLUDE_PATHS+=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/inc_dir
endif

##################################################################
#
# Include command definitions, platform specific 
# and STB specific makefiles.
#
##################################################################
# Remove unnecessary white spaces in variables used in platform.mk

COMPONENT_CC_OPTIONS_ADD:=$(strip $(COMPONENT_CC_OPTIONS_ADD))
COMPONENT_CC_OPTIONS_REMOVE:=$(strip $(COMPONENT_CC_OPTIONS_REMOVE))
COMPONENT_CPP_OPTIONS_ADD:=$(strip $(COMPONENT_CPP_OPTIONS_ADD))
COMPONENT_CPP_OPTIONS_REMOVE:=$(strip $(COMPONENT_CPP_OPTIONS_REMOVE))
PROJECT_PROCESS_OPTIONS_REMOVE:=$(strip $(PROJECT_PROCESS_OPTIONS_REMOVE))
PROJECT_PROCESS_OPTIONS_ADD:=$(strip $(PROJECT_PROCESS_OPTIONS_ADD))
COMPONENT_PROCESS_OPTIONS_REMOVE:=$(strip $(COMPONENT_PROCESS_OPTIONS_REMOVE))
COMPONENT_PROCESS_OPTIONS_ADD:=$(strip $(COMPONENT_PROCESS_OPTIONS_ADD))


include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk
-include $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/$(NDS_PLATFORM_ENDIAN)/$(NDS_PLATFORM_ENDIAN).mk
include $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/platform.mk

ifeq (YES,$(NDS_GENERATE_PREPROCESSED_FILES))
  ifeq (gcc, $(findstring gcc, $(LOCAL_PLATFORM_CC) $(PLATFORM_CC)))
    LOCAL_PLATFORM_CC_FLAGS+=-save-temps
  endif
endif


ifeq ($(NDS_USE_REL_PATHS), YES)

    # This will (hopefully) work through all paths in a string and convert them from absolute, to relative
    # $1 should be the ROOT (to be replaced by relative path)
    # $2 should be the CWD (used to calculate teh number of double dots required)
    # $3 should be the list of paths (within which the replacement occurs)
    define AbsToRelPath
    $(foreach CIP,$3,$(subst $1/,$(subst ../ ,../,$(foreach folder,$(subst /, ,$(subst $1/,,$2)),../)),$(CIP)))
    endef

    LOCAL_PLATFORM_DEP_FLAGS:=$(call AbsToRelPath,$(VOB_ROOT),$(CURDIR),$(LOCAL_PLATFORM_DEP_FLAGS))
    LOCAL_PLATFORM_CC_FLAGS:=$(call AbsToRelPath,$(VOB_ROOT),$(CURDIR),$(LOCAL_PLATFORM_CC_FLAGS))
    COMMON_CC_FLAGS:=$(call AbsToRelPath,$(VOB_ROOT),$(CURDIR),$(COMMON_CC_FLAGS))
    LOCAL_PLATFORM_CC:=$(call AbsToRelPath,$(VOB_ROOT),$(CURDIR),$(LOCAL_PLATFORM_CC))

endif

ifeq ($(NDS_USE_CCACHE), YES)
    export CCACHE_COMPILERCHECK=content
    LOCAL_PLATFORM_CC:=$(NDS_CCACHE_EXE) $(LOCAL_PLATFORM_CC)
endif

#
# KHarper 13/Oct/05
# Support source files with extension '.C' or '.c'
#

##################################################################
#
# Rules to convert .c files to objects and .c files to dependency files.
# Using this pattern rule imposes the restriction that makefiles must
# always be in the same directory as source files they compile.
#
##################################################################
ifeq (gcc, $(findstring gcc, $(LOCAL_PLATFORM_CC) $(PLATFORM_CC)))
  ifeq (,$(NDS_SRC_SUFFIX))
    NDS_SRC_SUFFIX := i
  endif
endif

LOCAL_C_FILES := $(basename $(COMPONENT_C_FILES))

#
# Define the files on which PC-LINT should be run
#
ifeq (,$(COMPONENT_LINT_C_FILES))
  COMPONENT_LINT_C_FILES := $(filter-out $(COMPONENT_EXCLUDE_LINT_C_FILES),$(COMPONENT_C_FILES))
endif
LOCAL_LINT_C_FILES := $(basename $(COMPONENT_LINT_C_FILES))

LOCAL_PREPROCESSED_FILES := $(notdir $(LOCAL_C_FILES:%=%.$(NDS_SRC_SUFFIX)))
LOCAL_PREPROCESSED_FILES += $(notdir $(LOCAL_C_FILES:%=%.s))
ifeq (YES,$(NDS_USE_PREPROCESSED_FILES))
  LOCAL_PREPROCESSED_LINT_FILES := $(notdir $(LOCAL_LINT_C_FILES:%=%.$(NDS_SRC_SUFFIX)))
  LOCAL_PREPROCESSED_LINT_FILES += $(notdir $(LOCAL_LINT_C_FILES:%=%.s))
  ifeq (,$(wildcard $(LOCAL_PREPROCESSED_FILES)))
    $(error please use NDS_GENERATE_PREPROCESSED_FILES=YES before trying to use preprocessed files)
  endif
  COMMON_C_OBJECTS := $(notdir $(LOCAL_C_FILES:%=%$(PLATFORM_OBJ_SUFFIX)))
  COMMON_C_OBJECTS := $(COMMON_C_OBJECTS:%=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%)
else
  COMMON_C_OBJECTS := $(LOCAL_C_FILES:%=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX))
endif

COMMON_C_DEPENDENCIES := $(LOCAL_C_FILES:%=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_DEPS_SUFFIX))

#
# Define the files on which GCOV should be run
#
ifeq (,$(COMPONENT_GCOV_C_FILES))
  COMPONENT_GCOV_C_FILES := $(filter-out $(COMPONENT_EXCLUDE_GCOV_C_FILES),$(COMPONENT_C_FILES))
endif
LOCAL_GCOV_C_FILES := $(basename $(COMPONENT_GCOV_C_FILES))
COMMON_GCOV_C_OBJECTS := $(LOCAL_GCOV_C_FILES:%=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX))

#
# Define the files on which OPROF should be run
#
ifeq (,$(COMPONENT_OPROF_C_FILES))
  COMPONENT_OPROF_C_FILES := $(filter-out $(COMPONENT_EXCLUDE_OPROF_C_FILES),$(COMPONENT_C_FILES))
endif
LOCAL_OPROF_C_FILES := $(basename $(COMPONENT_OPROF_C_FILES))
COMMON_OPROF_C_OBJECTS := $(LOCAL_OPROF_C_FILES:%=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX))

#
# Define the files on which WATCH_MEM should be run
#
ifeq (,$(COMPONENT_WATCH_MEM_C_FILES))
  COMPONENT_WATCH_MEM_C_FILES := $(filter-out $(COMPONENT_EXCLUDE_WATCH_MEM_C_FILES),$(COMPONENT_C_FILES))
endif
LOCAL_WATCH_MEM_C_FILES := $(basename $(COMPONENT_WATCH_MEM_C_FILES))
COMMON_WATCH_MEM_C_OBJECTS := $(LOCAL_WATCH_MEM_C_FILES:%=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX))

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
 .cpp \
 .h \
 $(PLATFORM_OBJ_SUFFIX) \
 $(PLATFORM_LIB_SUFFIX) \
 $(PLATFORM_DEPS_SUFFIX) \
 $(NDS_SRC_SUFFIX)


##################################################################
#
# Object file builder pattern rule. Note that the dependencies get
# built as part of the object file. This is not as described in
# the GNU manual, but a specific "advanced autodepency generation"
# system described in:
# 
#     http://make.paulandlesley.org/autodep.html
#
# Note the output path is in a build tree totally seperate from the sources.
##################################################################
##################################################################
#
# In the final action for this target we
# check if we need to lint this .c file.
#
##################################################################

# KHarper 13/Oct/05
# Support source files with extension '.C' or '.c'
#
ifeq ($(NDS_BUILD_DEPENDENCY),NO)
  PLATFORM_CC_BUILD_DEPENDENCY:=
  PLATFORM_CPP_BUILD_DEPENDENCY:=
endif

define LOCAL_COMPILE_OBJC
	$(PLATFORM_OBJC_BUILD_DEPENDENCY)
	$(PLATFORM_OBJC_BUILD_OBJECT)
endef

ifneq (,$(LOCAL_COMPILE_C_EXTRA_SCRIPT))
  define LOCAL_COMPILE_C
    $(PLATFORM_CC_BUILD_DEPENDENCY)
    $(PLATFORM_CC_BUILD_OBJECT)
    $(LOCAL_COMPILE_C_EXTRA_SCRIPT) $< $@ $(PLATFORM_CC_BUILD_OBJECT)
  endef
else
  define LOCAL_COMPILE_C
    $(PLATFORM_CC_BUILD_DEPENDENCY)
    $(PLATFORM_CC_BUILD_OBJECT)
  endef
endif

ifneq (,$(LOCAL_COMPILE_CPP_EXTRA_SCRIPT))
  define LOCAL_COMPILE_CPP
    $(PLATFORM_CPP_BUILD_DEPENDENCY)
    $(PLATFORM_CPP_BUILD_OBJECT)
    $(LOCAL_COMPILE_CPP_EXTRA_SCRIPT) $< $@ $(PLATFORM_CC_BUILD_OBJECT)
  endef
else
  define LOCAL_COMPILE_CPP
    $(PLATFORM_CPP_BUILD_DEPENDENCY)
    $(PLATFORM_CPP_BUILD_OBJECT)
  endef
endif

# Add the GCOV build options only for the required files
$(COMMON_GCOV_C_OBJECTS) : COMMON_CC_FLAGS+=$(PLATFORM_GCOV_CC_FLAGS)

# Add the OPROF build options only for the required files
$(COMMON_OPROF_C_OBJECTS) : COMMON_CC_FLAGS+=$(PLATFORM_OPROF_CC_FLAGS)

# Add the WATCH_MEM build options only for the required files
$(COMMON_WATCH_MEM_C_OBJECTS) : COMMON_CC_FLAGS+=$(PLATFORM_WATCH_MEM_CC_FLAGS)

# Add the DIAG_NBINARY_MODE option
ifeq (YES,$(DIAG_BINARY_MODE))
  LOCAL_DIAG_INCLUDE_PATHS:=$(addprefix -I,$(PLATFORM_CC_INCLUDE_PATHS))
  COMMON_CC_FLAGS+=`$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/diag_cc_hook "$(LOCAL_DIAG_INCLUDE_PATHS)" "$(LOCAL_PLATFORM_CC_DEFINE_FLAGS)" $<`
endif


ifeq (YES,$(NDS_USE_PREPROCESSED_FILES))

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(notdir %$(PLATFORM_OBJ_SUFFIX)) : %.$(NDS_SRC_SUFFIX)
	$(LOCAL_COMPILE_C)
ifeq ($<,$(filter $<,$(COMPONENT_LINT_C_FILES)))
	$(LOCAL_RUN_LINT)
endif

else

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX) : %.m
	$(LOCAL_COMPILE_OBJC)

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX) : %.c
	$(LOCAL_COMPILE_C)
ifeq ($<,$(filter $<,$(COMPONENT_LINT_C_FILES)))
	$(LOCAL_RUN_LINT)
endif

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX) : %.cpp
	$(LOCAL_COMPILE_CPP)
ifeq ($<,$(filter $<,$(COMPONENT_LINT_C_FILES)))
	$(LOCAL_RUN_LINT)
endif

$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(PLATFORM_OBJ_SUFFIX) : %.C
ifdef COMPONENT_TREAT_C_EXTENSION_AS_c
	$(LOCAL_COMPILE_C)
else
	$(LOCAL_COMPILE_CPP)
endif
ifeq ($<,$(filter $<,$(COMPONENT_LINT_C_FILES)))
	$(LOCAL_RUN_LINT)
endif

endif

##################################################################
# Run lint. Output is placed in text files (one per .c file)
# named <filename>.lint in the $(PROCESS_OR_LIBRARY_OUTPUT_PATH)
# in the build tree.
##################################################################
ifneq (,$(NDS_LINT_$(COMPONENT_NAME)))
LOCAL_LINT_ROOT:=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/lint_tmp_files

all:: prepare_linux_lint

# Some Lint files are only necessary when using a gcc compiler
ifeq ($(PLATFORM_CC),)
  LOCAL_GCC_LINT := $(LOCAL_PLATFORM_CC)
else
  LOCAL_GCC_LINT := $(PLATFORM_CC)
endif

ifeq (gcc, $(findstring gcc, $(LOCAL_GCC_LINT)))

prepare_linux_lint: $(LOCAL_LINT_ROOT) $(LOCAL_LINT_ROOT)/build_specific_compiler_options.lnt $(LOCAL_LINT_ROOT)/NDS_tmp_gcc_exceptions.lnt $(LOCAL_LINT_ROOT)/gcc-include-path.lnt $(LOCAL_LINT_ROOT)/lint_cmac.h $(LOCAL_LINT_ROOT)/lint_cppmac.h

$(LOCAL_LINT_ROOT):
	@echo Attempting to make directory $@
	$(COMMANDS_MKDIR) $@

$(LOCAL_LINT_ROOT)/build_specific_compiler_options.lnt:
	@echo '// Special handling for NDS box cross-compiler gcc' > $@
	@echo 'co-gcc_NDS.lnt' >> $@
	@echo 'NDS_tmp_gcc_exceptions.lnt' >> $@

$(LOCAL_LINT_ROOT)/NDS_tmp_gcc_exceptions.lnt:
	@echo '-d_Bool=char' >> $@

$(LOCAL_LINT_ROOT)/lint_empty.c:
	@touch $@

$(LOCAL_LINT_ROOT)/lint_empty.cpp:
	@touch $@

ifneq (NDS_INTEL_X86_WIN_STBS_02, $(NDS_PLATFORM))
$(LOCAL_LINT_ROOT)/gcc-include-path.lnt: $(LOCAL_LINT_ROOT)/lint_empty.c
	@$(LOCAL_GCC_LINT) -c -v $(LOCAL_LINT_ROOT)/lint_empty.c 2> $(LOCAL_LINT_ROOT)/lint_empty.log;\
	sed -ne '/#include <...> search starts here:/,/End of search list./p' < $(LOCAL_LINT_ROOT)/lint_empty.log|sed -e '1d'|sed -e '$$d'|sed -e 's/^ //g'|sed -e 's/^/-I/' >$@
else
$(LOCAL_LINT_ROOT)/gcc-include-path.lnt:
	@touch $@
endif	

$(LOCAL_LINT_ROOT)/lint_cmac.h: $(LOCAL_LINT_ROOT)/lint_empty.c
	@$(LOCAL_GCC_LINT) $(LOCAL_PLATFORM_CC_FLAGS) $(COMMON_CC_FLAGS) -E -dM $(LOCAL_LINT_ROOT)/lint_empty.c > $@

$(LOCAL_LINT_ROOT)/lint_cppmac.h: $(LOCAL_LINT_ROOT)/lint_empty.cpp
	@$(LOCAL_PLATFORM_CPP) $(LOCAL_PLATFORM_CPP_FLAGS) $(COMMON_CC_FLAGS) -E -dM $(LOCAL_LINT_ROOT)/lint_empty.cpp > $@
else
prepare_linux_lint:
endif


LINT_CONFIG :=
# These Lint defines can be used in the source files to enable/disable
# Lint check in some part of the code.
# LINT_ERRORS_ONLY removes all warning/notes/info checking
# NDS_RESTORE puts back the check configuration set in nds_c.lnt
# LINT_DEFINES += -DLINT_OFF="/*lint -save -e1? -e2? -e3? -e4? -e1?? */"
LINT_DEFINES := -DLINT_ERRORS_ONLY="/*lint -save -e4?? -e5?? -e6?? -e7?? -e8?? -e9?? */" 
LINT_DEFINES += -DLINT_RESTORE="/*lint -restore */"

LINT_COMPONENT_INCLUDE_PATHS:=$(PLATFORM_CC_INCLUDE_PATHS)

ifdef PROJECT_LINT_CONFIG
  LINT_CONFIG:=$(PROJECT_LINT_CONFIG)
endif

ifdef COMPONENT_LINT_CONFIG
  LINT_CONFIG:=$(COMPONENT_LINT_CONFIG)
endif

ifeq (stdout,$(NDS_LINT_$(COMPONENT_NAME)))
  export LINT_OUTPUT_FILE_SUFFIX:=_gcc
  # for users running lint on Linux using WINE, it is necessary to
  # reformat the output so it is unix style and not windows style
  ifeq (linux, $(NDS_HOST))
    LOCAL_FORMAT_LINT_OUTPUT:=| sed 's|\\|\/|g' | sed 's|^[A-Za-z]:||'
  endif
endif

ifeq ($(NDS_LINT_$(COMPONENT_NAME)), $(filter $(NDS_LINT_$(COMPONENT_NAME)), text stdout))
  ifneq ($(WARNING_LINT),)
    $(call WARNING, WARNING_LINT)
    LOCAL_RUN_LINT:=
  else
    ifeq (,$(LINT_CONFIG))
      LINT_CONFIG:=nds_c.lnt
    endif
    ifeq ($(NDS_LINT_$(COMPONENT_NAME)), text)
      define LOCAL_RUN_LINT
        $(COMMANDS_LINT) $(LINT_CONFIG) $(LOCAL_PLATFORM_CC_DEFINE_FLAGS) $(LINT_DEFINES) \
        -I$(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/inc/nds $(addprefix -I,$(LINT_COMPONENT_INCLUDE_PATHS)) \
        $<>$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(basename $<).lint
      endef
    else
      define LOCAL_RUN_LINT
        $(COMMANDS_LINT) $(LINT_CONFIG) $(LOCAL_PLATFORM_CC_DEFINE_FLAGS) $(LINT_DEFINES) \
        -I$(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/inc/nds $(addprefix -I,$(LINT_COMPONENT_INCLUDE_PATHS)) $< $(LOCAL_FORMAT_LINT_OUTPUT)
      endef
    endif
    define PRINT_LOCAL_RUN_LINT
      $(COMMANDS_LINT) $(LINT_CONFIG) $(LOCAL_PLATFORM_CC_DEFINE_FLAGS) $(LINT_DEFINES) \
      -I$(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/inc/nds $(addprefix -I,$(LINT_COMPONENT_INCLUDE_PATHS))
    endef
  endif
else
  LOCAL_RUN_LINT:=
endif

ifeq (xml,$(NDS_LINT_$(COMPONENT_NAME)))
  ifneq ($(WARNING_LINT),)
    $(call WARNING, WARNING_LINT)
    LOCAL_RUN_LINT:=
  else
    ifeq (,$(LINT_CONFIG))
      LINT_CONFIG:=nds_c.lnt
    endif
    define LOCAL_RUN_XML_LINT
      echo '<file name="$<">' > $@ 
      $(COMMANDS_LINT) $(LINT_CONFIG) $(LOCAL_PLATFORM_CC_DEFINE_FLAGS) $(LINT_DEFINES) \
      -I$(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/inc/nds $(addprefix -I,$(LINT_COMPONENT_INCLUDE_PATHS)) \
      $< >>$@ 
      echo '</file>' >> $@
    endef
    LINT_TARGET:= lint_xml_analysis 
    define LOCAL_RUN_LINT
      $(COMMANDS_RM) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$(basename $<).lint.xml
    endef
    define PRINT_LOCAL_RUN_LINT
      echo $(COMMANDS_LINT) $(LINT_CONFIG) $(LOCAL_PLATFORM_CC_DEFINE_FLAGS) $(LINT_DEFINES) \
      -I$(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/inc/nds $(addprefix -I,$(LINT_COMPONENT_INCLUDE_PATHS))
    endef	
  endif  
endif

ifeq ($(WARNING_LINT),)
LINT_SUFFIX := .lint.xml
#LINT_DIR := $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/lint
#LINT_OLD_DIR := $(NDS_BUILD_ROOT)/lint
LINT_DIR := $(NDS_BUILD_ROOT)/lint

#lint_xml_analysis:  $(LINT_DIR) $(LINT_DIR)/$(COMPONENT_NAME)$(LINT_SUFFIX) lint_xml_resources $(LINT_OLD_DIR)
lint_xml_analysis:  $(LINT_DIR) $(LINT_DIR)/$(COMPONENT_NAME)$(LINT_SUFFIX) lint_xml_resources
lint_xml_resources: $(LINT_DIR)/res $(LINT_DIR)/res/lint.xsl $(LINT_DIR)/res/sweetTitles.js
# To keep backward compatibility lint results must be copied in $(NDS_BUILD_ROOT)
#$(LINT_OLD_DIR): $(LINT_DIR)
#	@echo Attempting to make directory $@ ;\
#	$(COMMANDS_MKDIR) $@ ;\
#	$(COMMANDS_CP) -ru $(LINT_DIR)/* $@/ ;\
#	rm $@/copy_from* ;\
#	touch $@/copy_from_$(NDS_PLATFORM).txt ;\
#	chmod -R 777 $@

ifeq (YES,$(NDS_USE_PREPROCESSED_FILES))
$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(LINT_SUFFIX) : %.$(NDS_SRC_SUFFIX)
	$(LOCAL_RUN_XML_LINT)

COMMON_LINT_OBJECTS := $(notdir $(LOCAL_LINT_C_FILES:%=%$(LINT_SUFFIX)))
COMMON_LINT_OBJECTS := $(COMMON_LINT_OBJECTS:%=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%)
$(warning $(COMMON_LINT_OBJECTS))
else
$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(LINT_SUFFIX) : %.c
	$(LOCAL_RUN_XML_LINT)
	
$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(LINT_SUFFIX) : %.C
	$(LOCAL_RUN_XML_LINT)
	
$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(LINT_SUFFIX) : %.cpp
	$(LOCAL_RUN_XML_LINT)

COMMON_LINT_OBJECTS := $(COMPONENT_LINT_C_FILES:%.c=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(LINT_SUFFIX))
COMMON_LINT_OBJECTS := $(COMMON_LINT_OBJECTS:%.cpp=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(LINT_SUFFIX))
COMMON_LINT_OBJECTS := $(COMMON_LINT_OBJECTS:%.C=$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/%$(LINT_SUFFIX))
endif

$(LINT_DIR)/$(COMPONENT_NAME)$(LINT_SUFFIX): $(COMMON_LINT_OBJECTS)
	@echo '<?xml version="1.0"?>'                               > $@
	@echo '<?xml-stylesheet type="text/xsl" href="res/lint.xsl"?>' >> $@
	@echo '<nds component="$(COMPONENT_NAME)">'                >> $@
	@echo | sed -e "s/null/null/g" $^                          >> $@
	@echo '</nds>'                                             >> $@

$(LINT_DIR):
	@echo Attempting to make directory $@
	$(COMMANDS_MKDIR) $@

$(LINT_DIR)/res: $(LINT_DIR)
	$(COMMANDS_MKDIR) $@

$(LINT_DIR)/res/lint.xsl: $(NDS_TOOLS_ROOT)/tools/cots/pclint_win32/lint.xsl
	$(COMMANDS_CP) $< $@

$(LINT_DIR)/res/sweetTitles.js: $(NDS_TOOLS_ROOT)/tools/cots/pclint_win32/sweetTitles.js
	$(COMMANDS_CP) $< $@
endif
endif 
##################################################################
# Run gcov. C files are symlinked in the
# $(PROCESS_OR_LIBRARY_OUTPUT_PATH) in the build tree.
##################################################################
ifeq ($(NDS_GCOV_$(COMPONENT_NAME)),YES)
ifneq ($(CALL_FROM_PROCESS), YES)
gcov_link_source_files ::
		@for f in $(COMPONENT_GCOV_C_FILES);\
		do \
			$(COMMANDS_LN) $(NDS_ROOT)/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))/$$f $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$$f;\
f_path=`echo $$f | rev | cut -s -d "/" -f 2- | rev`;\
			if [ -n $$f_path ]; then \
				mkdir -p $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$$f_path/$$f_path;\
				$(COMMANDS_LN) $(NDS_ROOT)/components/$(LIBRARIES_DIR_$(COMPONENT_NAME))/$$f $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$$f_path/$$f;\
			fi;\
		done
else
gcov_link_source_files ::
endif
else
gcov_link_source_files ::
endif

##################################################################
#
# Clear the vpath if anything is set already.
#
##################################################################

vpath

##################################################################
#
# Common Rules.
#
##################################################################

######################################################
#
# Define the phony targets.
#
######################################################
.PHONY: clean
.PHONY: clean_all
.PHONY: clean_preprocessed
.PHONY: rebuild
.PHONY: create_output_repository
.PHONY: clobber
.PHONY: print_cmd_line
.PHONY: lint_only
#############################################################
#
# clean target removes all object and dependency files 
# from the build tree.
#
#############################################################
clean_all:: clean clean_preprocessed

ifeq ($(NDS_BUILD_DEPENDENCY),NO)
clean:: clean_lint
	-$(COMMANDS_RM) $(COMMON_C_OBJECTS)
else
clean:: clean_lint
	-$(COMMANDS_RM) $(COMMON_C_OBJECTS)
	-$(COMMANDS_RM) $(COMMON_C_DEPENDENCIES)
endif
clean_preprocessed::
	-$(COMMANDS_RM) $(LOCAL_PREPROCESSED_FILES)

clean_lint::
	@for f in $(LOCAL_LINT_C_FILES);\
	do \
		$(COMMANDS_RM) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$$f.lint.xml;\
	done
	


#############################################################
#
# Only runs the lint command.
#
#############################################################
ifeq ($(WARNING_LINT),)
ifneq ($(NDS_LINT_$(COMPONENT_NAME)),)
lint_only:: prepare_linux_lint create_output_repository run_lint $(LINT_TARGET)
else
lint_only::
endif
else
lint_only::
endif


#############################################################
#
# print_lint: only prints the lint command line on the 
# output, but doesn't perform the build 
# run_lint: runs the lint command. Used to run lint only 
# with no build nor link
#
#############################################################
ifneq (,$(NDS_LINT_$(COMPONENT_NAME)))
print_lint::
		@for f in $(COMPONENT_LINT_C_FILES);\
		do \
    		echo "** LINT command for $$f **";\
			$(PRINT_LOCAL_RUN_LINT) $$f;\
    		echo "** END LINT command for $$f **";\
		done
ifeq (xml,$(NDS_LINT_$(COMPONENT_NAME)))
run_lint::
	@for f in $(LOCAL_LINT_C_FILES);\
	do \
		$(COMMANDS_MKDIR_EX) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/`dirname $$f`;\
	done
else
ifeq (text,$(NDS_LINT_$(COMPONENT_NAME)))
run_lint::
	@for f in $(COMPONENT_LINT_C_FILES);\
	do \
		$(COMMANDS_MKDIR_EX) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/`dirname $$f`;\
		$(COMMANDS_LINT) $(LINT_CONFIG) $(LOCAL_PLATFORM_CC_DEFINE_FLAGS) $(LINT_DEFINES) \
		-I$(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/inc/nds $(addprefix -I,$(LINT_COMPONENT_INCLUDE_PATHS)) \
		$$f>$(PROCESS_OR_LIBRARY_OUTPUT_PATH)/$$f.lint;\
	done
else
ifeq (stdout,$(NDS_LINT_$(COMPONENT_NAME)))
run_lint::
	@for f in $(COMPONENT_LINT_C_FILES);\
	do \
		$(COMMANDS_MKDIR_EX) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)/`dirname $$f`;\
		$(COMMANDS_LINT) $(LINT_CONFIG) $(LOCAL_PLATFORM_CC_DEFINE_FLAGS) $(LINT_DEFINES) \
		-I$(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/inc/nds $(addprefix -I,$(LINT_COMPONENT_INCLUDE_PATHS)) $$f $(LOCAL_FORMAT_LINT_OUTPUT);\
	done
endif
endif
endif
else
print_lint::
run_lint::
prepare_linux_lint:
endif	

#############################################################
#
# Create the directory where the build products will go.
#
#############################################################
create_output_repository::
	$(call COMMANDS_MKDIR_EX,$(PROCESS_OR_LIBRARY_OUTPUT_PATH))

create_filesystem::
	$(call COMMANDS_MKDIR_EX,$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/drivers)
	$(call COMMANDS_MKDIR_EX,$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin)

#################################################################
# Error checking for publiclibs/privatelibs - 
#################################################################
# Check for error cases (applicable to library.mk and process.mk).
# i) a library defined in both publiclibs.mk and privatelibs.mk
# ii) a library defined in neither publiclibs.mk or privatelibs.mk
#################################################################

#################################################################
# Maintenance note from P.Thomas
#################################################################
# PUBLICLIBS and PRIVATELIBS are not used on the Fusion Build System
# All corresponding parts in this makefile are commented
# until there is maybe a new way of using them
#################################################################

#COMMON_PUBLICLIBS_DIR_AND_COMPONENT_PRIVATELIBS:=
#COMMON_PUBLICLIBS_DIR_AND_COMPONENT_PRIVATELIBS+=$(foreach lib, $(COMPONENT_PRIVATELIBS), $(if $(PUBLICLIBS_DIR_$(lib)),$(lib),))

#ifneq (,$(strip $(COMMON_PUBLICLIBS_DIR_AND_COMPONENT_PRIVATELIBS)))
#  $(error ERROR This build includes the following variable definitions: $(addprefix PUBLICLIBS_DIR_,$(COMMON_PUBLICLIBS_DIR_AND_COMPONENT_PRIVATELIBS)). These are probably defined in publiclibs.mk. However, the corresponding librar(y|ies): $(COMMON_PUBLICLIBS_DIR_AND_COMPONENT_PRIVATELIBS) is/are declared as COMPONENT_PRIVATELIBS in the component currently being built. Libraries must be declared and used as public or private, not both)
#endif

#COMMON_PRIVATELIBS_DIR_AND_COMPONENT_PUBLICLIBS:=
#COMMON_PRIVATELIBS_DIR_AND_COMPONENT_PUBLICLIBS+=$(foreach lib, $(COMPONENT_PUBLICLIBS), $(if $(PRIVATELIBS_DIR_$(lib)),$(lib),))

#ifneq (,$(strip $(COMMON_PRIVATELIBS_DIR_AND_COMPONENT_PUBLICLIBS)))
  #$(error ERROR This build includes the following variable definitions: $(addprefix PRIVATELIBS_DIR_,$(COMMON_PRIVATELIBS_DIR_AND_COMPONENT_PUBLICLIBS)). These are probably defined in a privatelibs.mk file. However, the corresponding librar(y|ies): $(COMMON_PRIVATELIBS_DIR_AND_COMPONENT_PUBLICLIBS) is/are declared as COMPONENT_PUBLICLIBS in the component currently being built. Libraries must be declared and used as public or private, not both)
#endif

#COMMON_PUBLICLIBS_DIR_NOT_DEFINED:=
#COMMON_PUBLICLIBS_DIR_NOT_DEFINED+=$(foreach lib, $(COMPONENT_PUBLICLIBS), $(if $(PUBLICLIBS_DIR_$(lib)),,$(lib)))

#ifneq (,$(strip $(COMMON_PUBLICLIBS_DIR_NOT_DEFINED)))
  #$(error ERROR the following librar(y|ies): $(COMMON_PUBLICLIBS_DIR_NOT_DEFINED) are defined as COMPONENT_PUBLICLIBS in the component currently being built but the variable(s): $(addprefix PUBLICLIBS_DIR_,$(COMMON_PUBLICLIBS_DIR_NOT_DEFINED)) are not defined. Add the missing definition(s) to publiclibs.mk in order to build these libraries)
#endif

#COMMON_PRIVATELIBS_DIR_NOT_DEFINED:=
#COMMON_PRIVATELIBS_DIR_NOT_DEFINED+=$(foreach lib, $(COMPONENT_PRIVATELIBS), $(if $(PRIVATELIBS_DIR_$(lib)),,$(lib)))

#ifneq (,$(strip $(COMMON_PRIVATELIBS_DIR_NOT_DEFINED)))
  #$(error ERROR the following librar(y|ies): $(COMMON_PRIVATELIBS_DIR_NOT_DEFINED) are defined as COMPONENT_PRIVATELIBS in the component currently being built but the variable(s): $(addprefix PRIVATELIBS_DIR_,$(COMMON_PRIVATELIBS_DIR_NOT_DEFINED)) are not defined. Add the missing definition(s) to privatelibs.mk in order to build these libraries)
#endif
##################################################################

##############################################################
#
# clobber removes directories created at the lowest level of 
# the build tree.
# It does not remove the higher level directories.
#
##############################################################

clobber::
	$(COMMANDS_RMDIR) $(PROCESS_OR_LIBRARY_OUTPUT_PATH) $(PROCESS_OR_LIBRARY_OUTPUT_PATH)

##################################################################
#
# Include dependency files.
#
##################################################################

ifneq (,$(COMMON_C_DEPENDENCIES))
    -include $(COMMON_C_DEPENDENCIES)
else
    LOCAL_MSG:= COMMON_C_DEPENDENCIES is NOT DEFINED!
    $(call WARNING, LOCAL_MSG)
endif

############################################################
# Build a list of libraries (public and private, source and prebuilt)
# that the current component (library or process)
# is dependent upon.
############################################################

##################################################################################
# Put libraries into correct link order, whether they are prebuilt or custom built.
# Allow a library from outside the repository to be built.
# These are specified as a fully qualified unix path in COMPONENT_SOURCE_LIBRARIES 
# COMPONENT_PREBUILT_OBJECTS and PROJECT_PREBUILT_LIBRARIES if necessary.
##################################################################################

# Definitions in publiclibs.mk or privatelibs.mk take precedence over those in libraries.mk

# COMMON_LIBRARIES stores the list of libraries required by 
# this component. Start by clearing this list.

COMMON_LIBRARIES:=
COMMON_LIBS:=

COMMON_LIBS+=$(foreach lib, $(LIBRARIES_SOURCE_LIBRARIES),$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(lib))/$(LIBRARY_DYN_OUTDIR_$(lib))/components/$(LIBRARIES_DIR_$(lib))/$(PLATFORM_LIB_PREFIX)$(lib)$(PLATFORM_LIB_SUFFIX_$(lib)))
COMMON_LIBS+=$(foreach lib,$(LIBRARIES_PREBUILT_LIBRARIES_REL),$(NDS_ROOT)/libraries/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_$(lib))/$(LIBRARY_DYN_OUTDIR_$(lib))/$(LIBRARIES_DIR_$(lib))/$(PLATFORM_LIB_PREFIX)$(lib)$(PLATFORM_LIB_SUFFIX_$(lib)))
COMMON_LIBS := $(strip $(COMMON_LIBS))

# Keep the link order defined by the developer in its component
# makefile, except for prebuilt libraries with an absolute path

define setLinkOrder
  $(strip $(filter $(1),$(LIBRARIES_PREBUILT_LIBRARIES_ABS)))
  $(strip $(filter %/$(PLATFORM_LIB_PREFIX)$(1)$(PLATFORM_LIB_SUFFIX),$(COMMON_LIBS)))
  $(strip $(filter %/$(PLATFORM_LIB_PREFIX)$(1)$(PLATFORM_LIB_DYN_SUFFIX),$(COMMON_LIBS)))
endef

COMMON_LIBRARIES:=$(foreach lib,$(strip $(COMPONENT_SOURCE_LIBRARIES)),$(call setLinkOrder,$(lib)))
COMMON_LIBRARIES := $(strip $(COMMON_LIBRARIES))

##################################################################
# End of File.
##################################################################
