#############################################################################
#  Copyright (c) 2009  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  epilogue.mk
#  Type of file :  makefile
#  Description  :  Platform support for the epilogue of the build
#                  This file is meant to be included at the end of the
#                  makefile for each profile
##############################################################################


LOCAL_CONFIG_FILES:=$(NDS_ROOT)/projects/$(NDS_PROJECT)/fs/NDS/config
LOCAL_PLATFORM_ROOT_PATH:=$(VOB_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/$(NDS_PLATFORM_ENDIAN)/$(NDS_OS_BUILD_TYPE)
LOCAL_PLATFORMS_CFG_PATH:=$(NDS_ROOT)/projects/common/platforms

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
    RUN_BUILD_ROOT:=$(shell cygpath -m $(NDS_BUILD_ROOT))
    NDS_BOOT_PROCESS_EXTENSION:=dll
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_LNUX_FLIP_01)
    RUN_BUILD_ROOT:=$(NDS_BUILD_ROOT)
    NDS_BOOT_PROCESS_EXTENSION:=so
endif

all::
epilogue::
	@echo "executing MHSI specific epilogue."
	@echo "Copying files to $@"

	$(COMMANDS_CP) -ruLv $(NDS_ROOT)/projects/common/fs $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)
	$(COMMANDS_CP) -ruLv $(NDS_ROOT)/projects/$(NDS_PROJECT)/NDS $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs
	$(COMMANDS_MKDIR_EX) $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/config
	tar -xvf $(NDS_ROOT)/projects/common/mhsi_test_dbs.tar.gz -C $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS
	

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
	@echo "STBS YES"
else
	@echo "STBS NO"
	@sed -i 's/reboot -f/reboot/' $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/unified_stop.sh
	-${COMMANDS_CP} -fruLv $(NDS_ROOT)/projects/check_results.sh $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)
endif


define create_xml
	echo "<?xml version=\"1.0\" encoding=\"utf-8\"?>";\
	echo "<StbsRunParameters xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" Version=\"1\">" ;\
	echo "  <Parameters xsi:type=\"FusionParametersTypeV1\" MiddlewareFamily=\"4097\">";\
	echo "    <InitProcessPath>$(RUN_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/bin/$(NDS_BOOT_PROCESS).$(NDS_BOOT_PROCESS_EXTENSION)";\
	echo "    </InitProcessPath>";\
	echo "    <NdsFileSystemPath>$(RUN_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS";\
	echo "    </NdsFileSystemPath>";\
	echo "  </Parameters>";\
	echo "</StbsRunParameters>"
endef

##################################################################
# End of File.
##################################################################


