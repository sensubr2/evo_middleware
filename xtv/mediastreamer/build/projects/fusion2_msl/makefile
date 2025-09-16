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
#  File Name    :  makefile
#  Type of file :  makefile
#  Description  :  Project makefile for Fusion 2 msl project.
##############################################################################
export DUNASH_CONFIG_DIR := $(NDS_ROOT)/../generic/test/dunash/config

# Dunash tests
export CPPFLAGS += -DMS_STREAM_EXPORT_FUSION -DMS_STREAM_IMPORT_FUSION 
LOCAL_COMPONENTS := tests/dunash/generator    
#LOCAL_COMPONENTS += system_libraries/diag/test/dunash/src #where the main of ms dunash process is

PROJECT_DEFINES += MS_STREAM_EXPORT_FUSION MS_STREAM_IMPORT_FUSION 
##################################################################
# PROJECT_PREBUILT_LIBRARIES
##################################################################
PROJECT_PREBUILT_LIBRARIES:=
PROJECT_MAKE_ARGS+= NDS_USE_CPP=YES

##################################################################
# DMS's public defines
##################################################################
include $(NDS_ROOT)/projects/DMS_xml_files/common_hd_pvr.mk


##################################################################
# List components which are built using the normal method,
##################################################################

LOCAL_COMPONENTS += ../processes/ms_process

##################################################################
#
# Include the common fusion2 project makefile
#
##################################################################
include $(NDS_ROOT)/projects/fusion2/makefile
##################################################################
#
# Defenitions of variables for the epilogue
#
##################################################################

# Legacy support if we're not using makecomponent.sh

ifndef CONFIG_PROFILES

# This defines the "base" profile for a specific STB. It will be override by the main value of NDS_MW_PROJECT
SUPPLEMENTAL_NDS_MW_PROJECT:=

# The final profile will be BASESET, PROJ,  DMS, DMS_PROJ
CONFIG_PROFILES:=BASESET

ifneq ($(SUPPLEMENTAL_NDS_MW_PROJECT), )
CONFIG_PROFILES+= $(SUPPLEMENTAL_NDS_MW_PROJECT)
endif

CONFIG_PROFILES+= $(NDS_MW_PROJECT)
CONFIG_PROFILES+= DMS

ifneq ($(SUPPLEMENTAL_NDS_MW_PROJECT), )
CONFIG_PROFILES+= DMS_$(SUPPLEMENTAL_NDS_MW_PROJECT)
endif

ifneq ($(NDS_MW_PROJECT), BSKYB_ADSMART)
CONFIG_PROFILES+= DMS_$(NDS_MW_PROJECT)
else
CONFIG_PROFILES+= BSKYB_HD_PVR
endif

endif

.PHONY: all
all::   epilogue

.PHONY: epilogue
epilogue:: start_epilogue end_epilogue

.PHONY: start_epilogue
start_epilogue:
	@echo "The MSL epilogue is starting..."
	
FusionConfigExport:
	@echo "Building FusionConfigExport for the local machine and putting the output at $(NDS_ROOT)/projects/$(NDS_PROJECT)/fs/NDS/"
	$(MAKE) -C $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigExport -f $(NDS_ROOT)/tools/nds/TOOLS_FUSIONCONFIG/FusionConfigUtils/FusionConfigExport/makefile.host OUTPUT_PATH:=$(NDS_ROOT)/projects/$(NDS_PROJECT)/fs/NDS/

# Copied from DMS's makefile
# Unfortunately, to ensure that realpath is used, we have to do this in this makefile epilogue
# rather than more logically within the make_scenario.sh - this is ultimately to remain in sync
# with the distributed CI system
.PHONY: GCOV
GCOV: 
	@echo "****************************************************************************"
	@echo "*  GCOV: for platform $(NDS_PLATFORM)"
	@echo "****************************************************************************"
	@echo "#!/bin/bash" > $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/gcovpath.sh
	@echo "mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/" >> $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/gcovpath.sh
	@echo "ln -s  /host $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)" >> $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/gcovpath.sh
	@chmod -R 777 $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/gcovpath.sh

.PHONY: end_epilogue
end_epilogue:
	@echo "The MSL epilogue is finished."

.PHONY: run_FusionConfigExport
run_FusionConfigExport:
	-mkdir -p $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/config
#	cp -f $(NDS_ROOT)/projects/DMS_xml_files/*xml $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/config
#	$(NDS_ROOT)/projects/$(NDS_PROJECT)/fs/NDS/FusionConfigExport AUTO  $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/config/  $(NDS_ROOT)/projects/DMS_xml_files/msl_test_config.xml $(CONFIG_PROFILES) $(LOCAL_CONFIG_PROFILE)
#hadar comment 2 last lines


	
.PHONY: cleanup_NDSresults 
cleanup_NDSresults:
	-rm -rf ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/results
	
# create client lrs/lrt 
# duplicate exist lrs/lrt for second client
# .PHONY: run_duplicate_client
# run_duplicate_client:
# 	@echo "Duplicate second client lrs/lrt"
# 	@python $(NDS_ROOT)/integration/msl/tests/duplicate_client.py \
# 	--path "$(NDS_ROOT)/integration/msl/tests/UPC_Network" \
# 	--client 1
    
##################################################################
# If an epilogue.mk exists for the platform, include it now.
# (epilogue target). This performs platform-specific epilogue actions.
# Currently, the platform epilogue actions defined in epilogue.mk take
# place after the project epilogue above.
##################################################################


-include $(NDS_ROOT)/platforms/$(NDS_PLATFORM)/epilogue.mk

##################################################################
# End of File.
##################################################################
