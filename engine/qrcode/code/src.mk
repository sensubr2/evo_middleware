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

COMPONENT_C_FILES:=qr.c
COMPONENT_C_FILES+=apiqrcode.c
COMPONENT_C_FILES+=qrbitmagic.c
COMPONENT_C_FILES+=qrencode.c
COMPONENT_C_FILES+=qrblocks.c
COMPONENT_C_FILES+=qrfifo.c
COMPONENT_C_FILES+=qrgaloisfield.c
COMPONENT_C_FILES+=qrmatrix.c
COMPONENT_C_FILES+=qrshuffle.c
COMPONENT_C_FILES+=qrtask.c

###################
# End of Makefile #
###################
