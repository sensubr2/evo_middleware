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
#  COMPONENT_C_FILES    Exported list of ".c" & ".cpp" files to be compiled,
#                       including relative path
#
##############################################################################

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENT_C_FILES :=

ifeq ($(FEATURE_IP_DMP_NAVIGATOR), used)
COMPONENT_C_FILES += memhelper.c
endif

ifeq ($(FEATURE_IP_PDL), used)
COMPONENT_C_FILES += list.c cobject.cpp cloggedobject.cpp clist.cpp cmutex.cpp
COMPONENT_C_FILES += clock.cpp csemaphore.cpp memhelper.c c64.cpp ctime.cpp
endif

ifeq ($(FEATURE_SYNC_AND_GO),used)
COMPONENT_C_FILES += list.c cobject.cpp cloggedobject.cpp clist.cpp cmutex.cpp
COMPONENT_C_FILES += clock.cpp csemaphore.cpp memhelper.c c64.cpp ctime.cpp
endif

ifeq ($(MIDDLEWARE), core)
COMPONENT_C_FILES += inittasks.c
endif

COMPONENT_C_FILES += common_utils.c
COMPONENT_C_FILES += common_utils_version.c


###################
# End of Makefile #
###################
