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
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################

	COMPONENT_C_FILES := xtvfs_low_disk_ver.c
	COMPONENT_C_FILES += xtvfs_ATA_Wrapper_low.c

# The following file should be included only if XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH is defined
# However, due to diffrences in cunit for Windows and Mor make systems, both NDS_DEFINES and PROJECT_DEFINES
# needs to be checked.
# Note: do not use TMP as a variable it will cause compilation issue with VC and ST20 (file protection issue)
TMP1 := $(NDS_DEFINES)
ifneq ($(findstring XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH, $(TMP1)), XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH)
	TMP1 := $(PROJECT_DEFINES)
endif
ifeq ($(findstring XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH, $(TMP1)), XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH)
	COMPONENT_C_FILES += SMARTSupport.c
endif

###################
# End of Makefile #
###################
