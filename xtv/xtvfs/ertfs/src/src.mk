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

COMPONENT_C_FILES := api.c apiutil.c block.c bss.c chkdsk.c  criterr.c diskinit.c drobj.c
COMPONENT_C_FILES += extndfil.c fndctgcl.c format.c partition.c pc_enum.c pc_memry.c
COMPONENT_C_FILES += pcconst.c ertfs_ver.c partition_calc.c xtvfsutil.c FSInfo.c
COMPONENT_C_FILES += RootDirCpyInit.c RootDirCpyRun.c WorkingSet.c

###################
# End of Makefile #
###################
