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
COMPONENT_C_FILES :=  xformat.c xtvfs_init.c xtvfs_disk.c xtvfs_dir.c xtvfs_file.c xtvfs_utils.c
COMPONENT_C_FILES += dir.c xtvfs_api_ver.c 
ifndef XTVSER_FEATURE_LEAN_XTVFS
COMPONENT_C_FILES += xtvfssmarttest.c xtvfs_observer_server.c xtvfs_testsupport.c
endif
COMPONENT_C_FILES += xtvfs_shutdown.c
COMPONENT_C_FILES += xtvfs_file_gc.c  FatChainExtentCompare.c


###################
# End of Makefile #
###################
