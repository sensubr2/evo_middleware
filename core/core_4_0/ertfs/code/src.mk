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
COMPONENT_C_FILES:=api.c
COMPONENT_C_FILES+=apiutil.c
COMPONENT_C_FILES+=block.c
COMPONENT_C_FILES+=bss.c
COMPONENT_C_FILES+=card.c
COMPONENT_C_FILES+=chkdsk.c
COMPONENT_C_FILES+=chkmedia.c
COMPONENT_C_FILES+=criterr.c
COMPONENT_C_FILES+=devio.c
COMPONENT_C_FILES+=drobj.c
COMPONENT_C_FILES+=format.c
COMPONENT_C_FILES+=ide_drv.c
COMPONENT_C_FILES+=lowl.c
COMPONENT_C_FILES+=pcconst.c
COMPONENT_C_FILES+=pc_enum.c
COMPONENT_C_FILES+=pc_memry.c
COMPONENT_C_FILES+=portio.c
COMPONENT_C_FILES+=portkernel.c
COMPONENT_C_FILES+=powmgmt.c
COMPONENT_C_FILES+=trueide.c
COMPONENT_C_FILES+=tstsh.c
COMPONENT_C_FILES+=ertfs_util.c
COMPONENT_C_FILES+=rtfsdem.c

#COMPONENT_C_FILES+=FL_DRVER.c
#COMPONENT_C_FILES+=RAMDISK.c
#COMPONENT_C_FILES+=ROMDISK.c
#COMPONENT_C_FILES+=RTPX.c
#COMPONENT_C_FILES+=RTPXPORT.c
#COMPONENT_C_FILES+=MKROM.c
#COMPONENT_C_FILES+=PCMCIA.c
#COMPONENT_C_FILES+=PCMCTRL.c
#COMPONENT_C_FILES+=PORTISR.c

###################
# End of Makefile #
###################
