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
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile catalog component C
#                  sources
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
#COMPONENTS_DIR := ../../..
COMPONENTS_DIR:= $(NDS_ROOT)/components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/core_4_0_libraries.mk
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := sqlite

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES+=SQLITE_OMIT_LOAD_EXTENSION=0
COMPONENT_CC_DEFINES+=SQLITE_HOMEGROWN_RECURSIVE_MUTEX
COMPONENT_CC_DEFINES+=SQLITE_OMIT_FLOATING_POINT=0
COMPONENT_CC_DEFINES+=SQLITE_OS_STB
## In android when mw is built as .so the simultanius access to sqlite causes issue
ifeq ($(FEATURE_ANDROID_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_THREADSAFE=1
else
COMPONENT_CC_DEFINES+=SQLITE_THREADSAFE=2
endif
COMPONENT_CC_DEFINES+=HAVE_POSIX_FALLOCATE=0
#MEMSYS5 has to enabled by default,else sqlite uses system memory which is not correct.
COMPONENT_CC_DEFINES+=SQLITE_ENABLE_MEMSYS5

ifneq ($(strip $(CORE_SQLITE_MAX_ATTACHED)),)
COMPONENT_CC_DEFINES+=SQLITE_MAX_ATTACHED=$(CORE_SQLITE_MAX_ATTACHED)
else
COMPONENT_CC_DEFINES+=SQLITE_MAX_ATTACHED=42
endif

ifeq ($(FEATURE_MHSI_SUPPORT), used)
ifeq ($(FEATURE_BFS_SUPPORT), used)
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
endif
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_NO_SYNC
COMPONENT_CC_DEFINES+=SQLITE_OMIT_SHARED_CACHE=0
COMPONENT_CC_DEFINES+=SQLITE_SORTER_PMASZ=0
COMPONENT_CC_DEFINES+=SQLITE_DEFAULT_PCACHE_INITSZ=0
COMPONENT_CC_DEFINES+=SQLITE_ENABLE_MEMORY_MANAGEMENT
endif
endif

# OFS is used in below features
# 	FEATURE_MDM_THUMBNAIL_CACHING
#	FEATURE_CHANNEL_LOGO


ifeq ($(FEATURE_CHANNEL_LOGO),IP)
COMPONENT_CC_DEFINES+=SQLITE_OS_OFS
endif

ifeq ($(FEATURE_MDM_THUMBNAIL_CACHING), used)
COMPONENT_CC_DEFINES+=SQLITE_OS_OFS
endif

ifeq ($(FEATURE_VOD_PHASE3), used)
COMPONENT_CC_DEFINES+=SQLITE_OS_UNIX=1
endif

ifeq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_OS_UNIX=1
COMPONENT_CC_DEFINES+=FEATURE_PPVR_SUPPORT
COMPONENT_CC_DEFINES+=SQLITE_OS_XFS
COMPONENT_CC_DEFINES+=SQLITE_OS_POSIX
ifeq ($(FEATURE_SAM),used)
COMPONENT_CC_DEFINES+=FEATURE_SAM
COMPONENT_CC_DEFINES+=SQLITE_OS_SAM
endif
ifeq ($(FEATURE_4K_SECTOR_DRIVE),used)
COMPONENT_CC_DEFINES+=FEATURE_4K_SECTOR_DRIVE
endif
endif

# Newly added for SQLITE v3.7.2
COMPONENT_CC_DEFINES+=SQLITE_OMIT_COMPILEOPTION_DIAGS
COMPONENT_CC_DEFINES+=SQLITE_32BIT_ROWID
COMPONENT_CC_DEFINES+=SQLITE_DISABLE_DIRSYNC
COMPONENT_CC_DEFINES+=SQLITE_DISABLE_LFS
COMPONENT_CC_DEFINES+=SQLITE_OMIT_AUTOVACUUM
COMPONENT_CC_DEFINES+=SQLITE_OMIT_BUILTIN_TEST
COMPONENT_CC_DEFINES+=SQLITE_OMIT_EXPLAIN
COMPONENT_CC_DEFINES+=SQLITE_OMIT_LOOKASIDE
COMPONENT_CC_DEFINES+=SQLITE_OMIT_TCL_VARIABLE
COMPONENT_CC_DEFINES+=SQLITE_OMIT_XFER_OPT
COMPONENT_CC_DEFINES+=SQLITE_OMIT_DATETIME_FUNCS

ifneq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+=SQLITE_OMIT_WAL
endif

ifeq (used, $(strip $(FEATURE_INFINITE_UX_SUPPORT)))
ifneq (used, $(strip $(FEATURE_EXT2_SUPPORT)))
COMPONENT_CC_DEFINES+= ENABLE_SQLITE_STORAGE_IN_XTVFS
endif
endif

#*********************************************************
# Include paths for this component
#*********************************************************
#COMPONENT_INCLUDE_PATHS :=

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################

