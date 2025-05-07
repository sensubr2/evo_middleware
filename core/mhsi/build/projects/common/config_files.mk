#  Copyright (c) 2013  : CISCO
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
#  Description  :  Project makefile for Fusion 2 MHSI project.
##############################################################################

CFG_SRC= $(NDS_ROOT)/projects/common/
CFG_DEST= $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/fs/NDS/config/
TEST_SRC= $(NDS_ROOT)/projects/common/

epilogue::
	$(NDS_BUILD_ROOT)/FusionConfig/FusionConfigExport AUTO $(CFG_DEST) $(CFG_SRC)/mhsi_master_config.xml BASESET $(NDS_PROJECT)
	$(NDS_BUILD_ROOT)/FusionConfig/FusionConfigExport AUTO $(CFG_DEST) $(TEST_SRC)/mhsi_test_config.xml BASESET $(NDS_PROJECT)
	$(NDS_BUILD_ROOT)/FusionConfig/FusionConfigExport AUTO $(CFG_DEST) $(TEST_SRC)/mhsi_system_config.xml BASESET $(NDS_PROJECT) $(NDS_PLATFORM)
	cd $(CFG_DEST); $(NDS_BUILD_ROOT)/FusionConfig/FusionConfigImport CFG2BIN $(CFG_DEST) *

