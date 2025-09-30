#############################################################################
#  Copyright (c) 2011  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Type of file :  makefile
#  Description  :  Project makefile for the Fusion 2 project.
##############################################################################
# Expected command line inputs:
# -----------------------------
# NDS_ROOT:=value
#   - The current directory
# NDS_BUILD_ROOT:=value
#   - Your choice, example c:/build1
# NDS_PLATFORM:=value
#	- win32
# NDS_PROJECT:=value
#	- fusion2
# NDS_STB:=value
#	- winpc
#
# Expected environment inputs:
# ----------------------------
# LIB  (see buildit)
#   -
# Example us usage:
# -----------------
# make NDS_PLATFORM:=win32 \
#      NDS_PROJECT:=fusion2 \
#      NDS_STB:=winpc \
#      NDS_ROOT:=<this directory> \
#      NDS_BUILD_ROOT:=c:/build1

include $(NDS_ROOT)/hosts/$(NDS_HOST)/commands.mk

##################################################################
# Identifiers as used in the name given to the verifier
# Refer to document STA16620
##################################################################

ifeq "$(PLATFORM_IDENTIFIER)" ""
$(warning TBD: PLATFORM_IDENTIFIER required - mod required to platform.mk)
endif

PRODUCT_IDENTIFIER:=
$(warning TBD: PRODUCT_IDENTIFIER required - mod required to project makefile)

PROJECT_IDENTIFIER:=
$(warning TBD: PROJECT_IDENTIFIER required - mod required to project makefile)

##################################################################
#
# Set GCOV options for all our libraries based on a single input.
# Allow command line to override. Must export to ensure submakes pick
# these up.
#
##################################################################

#TO BE ADDED

##################################################################
# PROJECT_PREBUILT_LIBRARIES
##################################################################

PROJECT_PREBUILT_LIBRARIES:=

##################################################################
# List components which are built using the normal method,
# others are handled using an explicit rule.
# Each of the following components should have a makefile in
# .../components/$(LOCAL_COMPONENT)
##################################################################

LOCAL_COMPONENTS:=
LOCAL_COMPONENTS+=common_middleware/ums/test

##################################################################
#
# Project-specific defines.
#
##################################################################
PROJECT_DEFINES:=UPNP_STATIC_LIB
PROJECT_DEFINES+=UMS_COMPONENT_TEST
PROJECT_DEFINES+=PLATFORM_$(NDS_PLATFORM)

# The following are UMS component build configuration options.
# Values are specifically for UMS test harness.
PROJECT_DEFINES+=UMS_PRJ_COMPONENT_ID=100
PROJECT_DEFINES+=UMS_PRJ_IF_ID_OFFSET=0u
PROJECT_DEFINES+=UMS_PRJ_MAX_NUM_CDS_PROPS=100
PROJECT_DEFINES+=UMS_PRJ_MAX_CDS_PROP_NAME_LEN=20
PROJECT_DEFINES+=UMS_PRJ_MAX_VENDOR_ST_VAR=1
PROJECT_DEFINES+=UMS_PRJ_MAX_PROP_VAL_BUFSIZE=50
PROJECT_DEFINES+=UMS_PRJ_MAX_LOC_ID_LEN=160
PROJECT_DEFINES+=UMS_PRJ_MAX_CDS_ITEM_MD_SIZE=5120
PROJECT_DEFINES+=UMS_PRJ_USE_PROCESS_CFG    
PROJECT_DEFINES+=UMS_PRJ_USE_PUBLIC_URI_LOCATORS

ifeq (UMS_EXTRA_DEBUG,$(NDS_DEFINES))
PROJECT_DEFINES+=UMS_EXTRA_DEBUG
endif

# We may symlink multiple projects to the same directory to avoid
# duplicating infrastructure. In that case, we really just want to
# tweak some PROJECT_DEFINES
ifeq (sysutil_xml,$(NDS_BUILD_PROJECT))
PROJECT_DEFINES+=SYSUTIL_TEST
endif

##################################################################
#
# Include the global fusion2 makefile in which the targets
# are defined
#
##################################################################

include $(NDS_ROOT)/projects/fusion2/makefile
-include $(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/postlink.mk

##################################################################
#
# Local-specific macros.
#
##################################################################

NDS_BUILD_PATH=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)
UMS_BUILD_ROOT=$(VOB_ROOT)/COMMON_MIDDLEWARE/UMS/build
UMS_RES= $(NDS_ROOT)/components/common_middleware/ums/test/component/res

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
ifeq ($(NDS_HOST),win32)
WIN_BUILD_PATH=$(shell cygpath -m $(NDS_BUILD_PATH))
else
WIN_BUILD_PATH=$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)
endif
STBS_PLATFORM= $(VOB_ROOT)/FUSIONOS_INPUT_DEL_2/DEL_NDS_INTEL_X86_WIN_STBS_02
STBS_OUT= $(NDS_BUILD_PATH)/STBS
STBS_COPPER= $(STBS_OUT)/STBS/Copper
STBS_CONFIG= $(STBS_COPPER)/Configurations

ums_epi_copy:
	@chmod -R a+rw $(NDS_BUILD_PATH)/fs/NDS/*
	-$(COMMANDS_MKDIR_EX) $(STBS_COPPER)
	-$(COMMANDS_CP) -rbuLv $(STBS_PLATFORM)/STBS/Copper/* $(STBS_COPPER)
	-$(COMMANDS_CP) -rbuLv $(STBS_PLATFORM)/Licence.dat $(STBS_OUT)
	-$(COMMANDS_CP) -rbuLv $(STBS_PLATFORM)/Root.dmx $(STBS_OUT)
	-$(COMMANDS_CP) -rbuLv $(UMS_BUILD_ROOT)/STBS_VS $(STBS_OUT)
	@chmod a+rwx $(STBS_OUT)/STBS_VS/*
	-$(COMMANDS_MKDIR_EX) $(STBS_CONFIG)/UMS
	-$(COMMANDS_CP) -rbuLv $(UMS_BUILD_ROOT)/config.dmx $(STBS_CONFIG)/UMS
	-$(COMMANDS_CP) -rbuLv $(STBS_CONFIG)/Reference/* $(STBS_CONFIG)/UMS

$(STBS_COPPER)/ums.xml: $(STBS_OUT)/STBS_VS/ums.xml.template
	sed 's?@OUTDIR@?$(WIN_BUILD_PATH)?g' $< > $@

$(STBS_OUT)/ums.bat: $(STBS_OUT)/STBS_VS/ums.bat.template
	sed 's?@OUTDIR@?$(WIN_BUILD_PATH)?g' $< > $@
	@chmod a+x $@

STBS_TARGETS:=ums_epi_copy $(STBS_COPPER)/ums.xml $(STBS_OUT)/ums.bat
else
STBS_TARGETS:=
endif

FC_EXPORT=$(NDS_BUILD_ROOT)/FusionConfig/FusionConfigExport
CFG_SRC= $(NDS_ROOT)/components/common_middleware/ums/inc/config
CFG_DEST= $(NDS_BUILD_PATH)/fs/NDS/config

$(CFG_DEST)/ums_default.cfg: CFG_PROFILE=BASESET UMS_DEFAULT_TEST
$(CFG_DEST)/ums_ud_short_list.cfg: CFG_PROFILE=BASESET UMS_UD_SHORT_LIST_TEST
$(CFG_DEST)/ums_ud_low_mem.cfg: CFG_PROFILE=BASESET UMS_UD_LOW_MEM_TEST

$(CFG_DEST)/%.cfg: $(CFG_SRC)/ums_test_config.xml
	mkdir -p $(NDS_BUILD_PATH)/fs/NDS/upnp
	$(FC_EXPORT) AUTO $(CFG_DEST)/ $< $(CFG_PROFILE)
	mv $(CFG_DEST)/ums.cfg $@

copy_res:
	-$(COMMANDS_CP) -r $(UMS_RES)  $(NDS_BUILD_PATH)/fs/NDS

# In the epilogue we locate broken symlinks and remove them (these are
# only present with NDS_USE_SHORT_INCLUDE_PATH:=YES).
epilogue:: copy_res $(STBS_TARGETS) \
           $(CFG_DEST)/ums_default.cfg \
           $(CFG_DEST)/ums_ud_short_list.cfg \
           $(CFG_DEST)/ums_ud_low_mem.cfg
           
	-find -L $(NDS_BUILD_PATH)/inc_dir/config -type l -delete
