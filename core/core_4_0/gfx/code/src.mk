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
COMPONENT_C_FILES:=gfx_sp.c
COMPONENT_C_FILES+=gfx_task.c
COMPONENT_C_FILES+=gfx_vid.c
COMPONENT_C_FILES+=marquee.c

#ifeq (used, $(SOURCE_PNGDECODE))
COMPONENT_C_FILES+=apipng.c
COMPONENT_C_FILES+=png.c
COMPONENT_C_FILES+=pngerror.c
COMPONENT_C_FILES+=pngget.c
COMPONENT_C_FILES+=pngmem.c
COMPONENT_C_FILES+=pngpread.c
COMPONENT_C_FILES+=pngread.c
COMPONENT_C_FILES+=pngrio.c
COMPONENT_C_FILES+=pngrtran.c
COMPONENT_C_FILES+=pngrutil.c
COMPONENT_C_FILES+=pngset.c
COMPONENT_C_FILES+=pngtrans.c
COMPONENT_C_FILES+=adler32.c
COMPONENT_C_FILES+=crc32.c
COMPONENT_C_FILES+=infblock.c
COMPONENT_C_FILES+=infcodes.c
COMPONENT_C_FILES+=inffast.c
COMPONENT_C_FILES+=inflate.c
COMPONENT_C_FILES+=inftrees.c
COMPONENT_C_FILES+=infutil.c
COMPONENT_C_FILES+=zutil.c
#endif

COMPONENT_C_FILES+=apigif.c

ifeq (used, $(FEATURE_GIF_IMAGE))
COMPONENT_C_FILES+=gif.c
#COMPONENT_C_FILES+=gfx_agif.c
COMPONENT_C_FILES+=gif_call.c
COMPONENT_C_FILES+=gif_agif.c
COMPONENT_C_FILES+=gif_task.c
endif

###################
# End of Makefile #
###################
