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
ifeq ($(strip $(FEATURE_JPEG_IMAGE)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jcomapi.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdapimin.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdapistd.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdatadst.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdatasrc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdcoefct.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdcolor.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jddctmgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdhuff.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdinput.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdmainct.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdmarker.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdmaster.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdmerge.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdphuff.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdpostct.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jdsample.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jerror.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jidctflt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jidctfst.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jidctint.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jidctred.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jmemmgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jmemnobs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jquant1.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jquant2.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)libjpeg/code/jutils.c
endif
###################
# End of Makefile #
###################
