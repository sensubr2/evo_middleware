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
COMPONENT_CC_DEFINES+=SQLITE_OS_OTHER=1
COMPONENT_CC_DEFINES+=SQLITE_OMIT_LOAD_EXTENSION=0
ifeq ($(FEATURE_SARFT_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_THREADSAFE=1
endif
COMPONENT_CC_DEFINES+=SQLITE_HOMEGROWN_RECURSIVE_MUTEX
COMPONENT_CC_DEFINES+=SQLITE_OMIT_SHARED_CACHE=0
COMPONENT_CC_DEFINES+=SQLITE_OMIT_FLOATING_POINT=0
COMPONENT_CC_DEFINES+=SQLITE_NO_SYNC
COMPONENT_CC_DEFINES+=SQLITE_OS_STB

# BFS is used in below features
# 	FEATURE_REMOTEDIAG_PANORAMA
# 	FEATURE_EPG_ADS
# 	FEATURE_ADVANCE_SEARCH
# 	FEATURE_EIT_CACHE_IN_FLASH
# 	FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
#	FEATURE_MHSI_SUPPORT
#	FEATURE_CHANNEL_LOGO
#	FEATURE_PCDB_SUPPORT

# UNIX is used in below features
# 	FEATURE_SARFT_SUPPORT
#	FEATURE_PCDB_SUPPORT - if FEATURE_TMPFS_SUPPORT is defined, UNIX is used else, BFS

# OFS is used in below features
# 	FEATURE_MDM_THUMBNAIL_CACHING
#	FEATURE_CHANNEL_LOGO

ifeq ($(FEATURE_REMOTEDIAG_PANORAMA),used)
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
COMPONENT_CC_DEFINES+=SQLITE_OS_UNIX
endif

ifeq ($(FEATURE_EPG_ADS),used)
ifeq ($(FEATURE_TMPFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_OS_UNIX
else
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
endif
endif

ifeq ($(FEATURE_ADVANCE_SEARCH),used)
ifneq ($(FEATURE_MHSI_SUPPORT),used)
ifeq ($(FEATURE_TMPFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_OS_UNIX
else
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
endif
endif
endif


ifeq ($(FEATURE_EIT_CACHE_IN_FLASH),used)
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
endif

ifeq ($(FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
endif

ifeq ($(FEATURE_MHSI_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
endif

ifeq ($(FEATURE_CHANNEL_LOGO),IP)
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
COMPONENT_CC_DEFINES+=SQLITE_OS_OFS
else
ifeq ($(FEATURE_CHANNEL_LOGO),BROADCAST)
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
endif
endif

ifeq ($(FEATURE_MDM_THUMBNAIL_CACHING), used)
COMPONENT_CC_DEFINES+=SQLITE_OS_OFS
endif

ifeq ($(FEATURE_SARFT_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_OS_UNIX
endif

ifeq ($(FEATURE_PCDB_SUPPORT),used)
ifeq ($(FEATURE_TMPFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=SQLITE_OS_UNIX
else
COMPONENT_CC_DEFINES+=SQLITE_OS_BFS
endif
endif

# While IRIS-SDK uses 3.7.2 sqlite version to support VFS sqlite3_vfs_find("unix://")
ifeq ($(IRIS_CLIENT), used)
COMPONENT_CC_DEFINES+=SQLITE_OS_UNIX=1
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

#COMPONENT_CC_DEFINES+=SQLITE_OMIT_REINDEX
#COMPONENT_CC_DEFINES+=SQLITE_OMIT_VACUUM
#COMPONENT_CC_DEFINES+=SQLITE_OMIT_WAL
#COMPONENT_CC_DEFINES+=SQLITE_OMIT_WSD
#COMPONENT_CC_DEFINES+=SQLITE_OMIT_ANALYZE
#COMPONENT_CC_DEFINES+=SQLITE_OMIT_TRIGGER=0
#COMPONENT_CC_DEFINES+=SQLITE_OMIT_DATETIME_FUNCS=0
#COMPONENT_CC_DEFINES+=SQLITE_OMIT_TRACE=0
#COMPONENT_CC_DEFINES+=SQLITE_OMIT_VIRTUALTABLE=0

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


