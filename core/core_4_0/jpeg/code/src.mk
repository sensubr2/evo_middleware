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
COMPONENT_C_FILES:=jdapi.c

ifeq ($(FEATURE_JPEG_IMAGE),used)
COMPONENT_C_FILES+=jcomapi.c
COMPONENT_C_FILES+=jdapimin.c
COMPONENT_C_FILES+=jdapistd.c
COMPONENT_C_FILES+=jdatadst.c
COMPONENT_C_FILES+=jdatasrc.c
COMPONENT_C_FILES+=jdcoefct.c
COMPONENT_C_FILES+=jdcolor.c
COMPONENT_C_FILES+=jddctmgr.c
COMPONENT_C_FILES+=jdfileparser.c
COMPONENT_C_FILES+=jdhuff.c
COMPONENT_C_FILES+=jdinput.c
COMPONENT_C_FILES+=jdinternals.c
COMPONENT_C_FILES+=jdmainct.c
COMPONENT_C_FILES+=jdmarker.c
COMPONENT_C_FILES+=jdmaster.c
COMPONENT_C_FILES+=jdmerge.c
COMPONENT_C_FILES+=jdphuff.c
COMPONENT_C_FILES+=jdpostct.c
COMPONENT_C_FILES+=jdsample.c
COMPONENT_C_FILES+=jerror.c
COMPONENT_C_FILES+=jidctflt.c
COMPONENT_C_FILES+=jidctfst.c
COMPONENT_C_FILES+=jidctint.c
COMPONENT_C_FILES+=jidctred.c
COMPONENT_C_FILES+=jmemmgr.c
COMPONENT_C_FILES+=jmemnobs.c
COMPONENT_C_FILES+=jquant1.c
COMPONENT_C_FILES+=jquant2.c
COMPONENT_C_FILES+=jutils.c
endif

###################
# End of Makefile #
###################
