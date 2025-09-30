# This makefile fragment is _NOT_ part of the NDS makesystem.
# However it tries to reuse data that has been specified within the
# NDS makesystem.
#
# Pulls in definitions from NDS make system and executes a style
# checker.  The style checker must take arguments from the command
# line like a compiler. Specifically, the -I and -D options.
#
# Override the style checker from the command line by setting
# LINT. Set LINTEXT to specify the extension of the files to create.
#
# Override the style checker options from the command line by setting
# LINTFLAGS
#
# Append style checks options from the command line by setting XTRAFLAGS
#
# Get verbose output by setting V=1
#
# The default behaviour is to save warnings to a file, and output them
# on stdout. Redirect warnings away from stdout with R=1.

.SUFFIXES:
.PHONY: all dump clean help

# Some common binaries
GREP:=grep
AWK:=awk
SORT:=sort
PR:=pr
SED:=sed

# The root of this clearcase view (absolute and relative). Use sed to
# get the relative path
CC_ROOT_ABS:=$(subst /$(MY_HOME),,$(PWD))
CC_ROOT_REL:=$(shell echo $(MY_HOME) | $(SED) "s/[^/]*/../g")

MY_COMP:=$(lastword $(subst /, ,$(MY_HOME)))

# Where the NDS makesystem is based
NDS_MK_ROOT:=$(CC_ROOT_REL)/BUILD_SYSTEM/COMMON_MAKEFILES

# Reuse standard make LINT variables.
# Hardcode the directory for now. Should really just rely on it being
# in the path
LINT:=~kilroyd/checkstyle/checkstyle.pl
LINTEXT:=style
LINTFLAGS:=--fusion --root $(CC_ROOT_REL)
LINTFLAGS+=$(XTRAFLAGS)

# Check headers independently of source.
DO_HEADERS?=1

####################
# Set variables up for NDS make system
NDS_ROOT:=$(MY_BLD)
NDS_BUILD_TYPE:=debug
NDS_MW_PROJECT:=FUSION_2
COMPONENTS_DIR:=$(NDS_ROOT)/components
NDS_PLATFORM:=SAM_BCM_MIPS4K_LNUX_DARWIN_03
NDS_HOST:=linux
NDS_FUSIONOS:=FUSIONOS_3
NDS_PLATFORM_ENDIAN:=BigEndian
LOCAL_PLATFORM_ENDIAN:=BIG
NDS_BUILD_PROJECT:=fusion2_ums

# Pull stuff in from NDS make system
ifneq (,$(wildcard $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/$(NDS_MW_PROJECT).mk))
 include $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/$(NDS_MW_PROJECT).mk
else
 -include $(NDS_ROOT)/projects/fusion2/profiling/$(NDS_MW_PROJECT).mk
endif
include $(NDS_ROOT)/projects/fusion2/fusion_profile.mk

ifneq (,$(wildcard $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/build_options.mk))
 include $(NDS_ROOT)/projects/$(NDS_BUILD_PROJECT)/build_options.mk
else
 -include $(NDS_ROOT)/projects/fusion2/build_options.mk
endif

-include src.mk
-include pp_options.mk

# In the NDS make system the platform makefiles assemble the global
# and component options, and append their own, which means we can't
# just get the platform options.
# There aren't that many, so just set platform options for samsung
PLATFORM_ROOT:=$(CC_ROOT_REL)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)
#-include $(PLATFORM_ROOT)/$(NDS_PLATFORM_ENDIAN)/$(NDS_PLATFORM_ENDIAN).mk
#include $(PLATFORM_ROOT)/platform.mk
PLATFORM_CC_INCLUDE_PATHS:=$(PLATFORM_ROOT)/inc/CDI_INC/include \
	$(PLATFORM_ROOT)/inc \
	$(PLATFORM_ROOT)/inc/nds \
	$(PLATFORM_ROOT)/inc/CDI_INC/include
PLATFORM_CC_DEFINES:=CDI_IOCTL_DEFINITIONS=\"$(STB_CDI_IOCTL_DEF)\" \
	CDI \
	IS_$(LOCAL_PLATFORM_ENDIAN)_ENDIAN \
	__$(LOCAL_PLATFORM_ENDIAN)_ENDIAN \
	_XOPEN_SOURCE=600 \
	__USE_XOPEN2K \
	_GNU_SOURCE \

#######################
# So here's our custom makefile

define print_var
 @echo $(1)=$($(1))
endef

# Setup redirections.
# Always drop errors into .err files.
# Always filter out Info from stdout.
R?=0
ifeq ($(R),1)
 REDIR=>$@ 2>$@.errs
else
 # Pipe output to a file _and_ STDOUT. For stdout, also filter out Info.
 # The || true prevents the command from failing
 REDIR=2>$@.errs | tee $@ | $(GREP) -v "Info:" || true
endif

# Commands we can run
cmd_LINT=$(LINT.c) $< $(REDIR)
cmd_DEP=$(CC) $(CPPFLAGS) -MM -MP -MG -MT $@ -MF $@.deps $<
cmd_CLEAN=$(RM) $(OUTPUT_FILES) $(DEPS) $(ERRS)

# What to print if running silent
quiet_cmd_LINT=CHECK $<
quiet_cmd_DEP=DEPENDENCY $<
quiet_cmd_CLEAN=CLEAN $(MY_COMP)

# Control verbosity. Set V=1 on command line to list commands
V?=0
ifeq ($(V),0)
 quiet:=quiet_
else
 quiet:=
endif

cmd=@$(if $($(quiet)cmd_$(1)), \
	echo ' $($(quiet)cmd_$(1))' &&) \
     $(cmd_$(1))

# Generate preprocessor flags
INCS:=$(patsubst %,-I%, \
		$(COMPONENT_INCLUDE_PATHS) \
		$(GLOBAL_INCLUDE_PATHS) \
		$(PLATFORM_CC_INCLUDE_PATHS))
DEFS:=$(patsubst %,-D%, \
		$(GLOBAL_DEFINES) $(PLATFORM_CC_DEFINES) \
		$(PROJECT_DEFINES) \
		$(COMPONENT_CC_DEFINES) \
		$(NDS_DEFINES))
CPPFLAGS:=$(INCS) $(DEFS)

ifeq ($(DO_HEADERS),1)
 # This is a hack. The header files need to be checked independently to
 # the c files. Really you want to run dependency checks on the c
 # files, then push the headers found through the style checker.
 COMPONENT_H_FILES:=$(foreach dir,$(MY_HEADERS),$(shell find $(dir) -name "*.h"))
else
 COMPONENT_H_FILES:=
endif

OUTPUT_FILES:=$(COMPONENT_C_FILES:%.c=%.c.$(LINTEXT)) \
	$(COMPONENT_H_FILES:%.h=%.h.$(LINTEXT))
DEPS:=$(OUTPUT_FILES:.$(LINTEXT)=.$(LINTEXT).deps)
ERRS:=$(OUTPUT_FILES:.$(LINTEXT)=.$(LINTEXT).errs)

all: $(OUTPUT_FILES)

clean:
	$(call cmd,CLEAN)

# Target to print out useful variables
dump:
	@echo ---
	@echo style_core.mk variables
	$(call print_var,CC_ROOT_ABS)
	$(call print_var,CC_ROOT_REL)
	@echo
	@echo NDS make system inputs
	$(call print_var,NDS_PLATFORM)
	$(call print_var,NDS_BUILD_PROJECT)
	$(call print_var,NDS_MW_PROJECT)
	$(call print_var,NDS_DEFINES)
	@echo
	@echo NDS make system internals
	$(call print_var,FUSION_PROFILE_DEFINES)
	$(call print_var,GLOBAL_DEFINES)
	$(call print_var,GLOBAL_INCLUDE_PATHS)
	$(call print_var,PROJECT_DEFINES)
	$(call print_var,COMPONENT_C_FILES)
	$(call print_var,COMPONENT_CC_DEFINES)
	$(call print_var,COMPONENT_INCLUDE_PATHS)
	$(call print_var,PLATFORM_CC_DEFINES)
	$(call print_var,PLATFORM_CC_INCLUDE_PATHS)
	@echo ---

# This target lists the main targets in this file
help:
	@echo This makefile is intended to run compiler-like executables on component source
	@echo code, with the options that the NDS make system would pass. By default it
	@echo executes a custom style checker.
	@echo
	@echo The following are example of programs that should work:
	@echo
	@echo "lint-nt.exe   PC-Lint http://www.gimpel.com"
	@echo "cccc          C and C++ Code Counter http://www.sourceforge.net/projects/cccc"
	@echo "splint        Secure Programming Lint http://www.splint.org"
	@echo "checkpatch.pl Linux kernel style checker"
	@echo "              http://git.kernel.org/?p=linux/kernel/git/torvalds/linux-2.6.git"
	@echo
	@echo Make targets:
	@$(MAKE) -f style.mk --print-data-base --question |	\
	$(GREP) -v -e '^no-such-target' -e '^makefile' |	\
	$(AWK) '/^[^.%\t][-A-Za-z0-9_]*:/ 			\
	        { print substr($$1, 1, length($$1)-1) }' |	\
	$(SORT) |						\
	$(PR) --omit-pagination --width=80 --columns=4

%.$(LINTEXT): %
	$(call cmd,DEP)
	$(call cmd,LINT)

# Include generated dependencies, if available.
-include $(DEPS)
