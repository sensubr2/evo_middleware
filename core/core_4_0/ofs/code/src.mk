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
#  Description  :  Script to define C source files for compiling smp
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################




ifeq ($(APP), harmg4)

COMPONENT_C_FILES:=ofsupdte.c
COMPONENT_C_FILES+=ofsconn.c
COMPONENT_C_FILES+=ofscache.c
COMPONENT_C_FILES+=ofshttp.c
COMPONENT_C_FILES+=ofsinit.c
COMPONENT_C_FILES+=ofsremov.c
COMPONENT_C_FILES+=ofsread.c
COMPONENT_C_FILES+=ofsseek.c
COMPONENT_C_FILES+=ofsopen.c
COMPONENT_C_FILES+=ofsapi.c
COMPONENT_C_FILES+=ofsclose.c
COMPONENT_C_FILES+=ofspost.c
COMPONENT_C_FILES+=ofsusbfs.c
COMPONENT_C_FILES+=ofstask.c
COMPONENT_C_FILES+=ofslinuxfsutil.c


else

ifeq ($(APP), ffextract)
COMPONENT_C_FILES:=ofsupdte.c
COMPONENT_C_FILES+=ofsconn.c
COMPONENT_C_FILES+=ofscache.c
COMPONENT_C_FILES+=ofshttp.c
COMPONENT_C_FILES+=ofsinit.c
COMPONENT_C_FILES+=ofsremov.c
COMPONENT_C_FILES+=ofsread.c
COMPONENT_C_FILES+=ofsseek.c
COMPONENT_C_FILES+=ofsopen.c
COMPONENT_C_FILES+=ofsapi.c
COMPONENT_C_FILES+=ofsclose.c
COMPONENT_C_FILES+=ofspost.c
COMPONENT_C_FILES+=ofsusbfs.c
COMPONENT_C_FILES+=ofstask.c
COMPONENT_C_FILES+=ofstrg.c
COMPONENT_C_FILES+=ofslinuxfsutil.c


else

COMPONENT_C_FILES:=ofscache.c
COMPONENT_C_FILES+=ofsclose.c
COMPONENT_C_FILES+=ofsconn.c
COMPONENT_C_FILES+=ofsapi.c
COMPONENT_C_FILES+=ofsdsmcc.c
COMPONENT_C_FILES+=ofsfile.c
COMPONENT_C_FILES+=ofshttp.c
COMPONENT_C_FILES+=ofsinit.c
COMPONENT_C_FILES+=ofsopen.c
COMPONENT_C_FILES+=ofspost.c
COMPONENT_C_FILES+=ofsread.c
COMPONENT_C_FILES+=ofsremov.c
COMPONENT_C_FILES+=ofstask.c
COMPONENT_C_FILES+=ofstrg.c
COMPONENT_C_FILES+=ofsupdte.c
COMPONENT_C_FILES+=ofswrite.c
COMPONENT_C_FILES+=ofslinuxfsutil.c

ifeq ($(APP), droid)
COMPONENT_C_FILES+=ofsusbfs.c
else ifeq ($(FEATURE_GENIE_SUPPORT),used)
COMPONENT_C_FILES+=ofsusbfs.c
else ifeq ($(FEATURE_FAT_SUPPORT),used)
COMPONENT_C_FILES+=ofsusbfs.c
else ifeq ($(FEATURE_TMPFS_SUPPORT),used)
COMPONENT_C_FILES+=ofsusbfs.c
endif

COMPONENT_C_FILES+=ofsseek.c
COMPONENT_C_FILES+=ofsdir_op.c

endif
endif

# ULive01480904
ifeq ($(FEATURE_OPEN_RG_SUPPORTED), used)
COMPONENT_C_FILES+=ofsopenrg.c
endif

###################
# End of Makefile #
###################
