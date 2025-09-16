##############################################################################
#  Copyright (c) 2006  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Type of file :  makefile
#  Description  :  src.mk for MFS (sub-component of MSM)
#
##############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version
#
##############################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                                 Description
#  ----                                 -----------
#  DEPENDANT_COMPONENTS					List of sub-components that this 
#										component relies on; if such exist the 
#										sub-components must be compiled before 
#										this one
#
#  CPPDEFINES							Compiler flags list; consist of
#										variables received from the makefile 
#										that called us AND compiler flags
#										needed specifically for this component
#
#  SRCS									Space-separated list of .c source 
#										files for this component
#
##############################################################################

DEPENDANT_COMPONENTS := \



SRCS := \
mfs_init.c \
mfs_low.c \
mfs_storage.c \
mfs_algebra.c \
msm_mfs.c \
mfs_util.c 

SRCS += mfs_storage_wrapper.c
SRCS += mfs_gc.c
SRCS += mfs_reboot.c
SRCS += mfs_disk_man.c
SRCS += mfs_serialize.c

