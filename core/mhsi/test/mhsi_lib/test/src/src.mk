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
#  Description  :  Script to define C source files for compiling mhsi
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
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/fparser.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/mock_cmcf.c
COMPONENT_C_FILES +=$(SOURCE_OFFSET)/mock_zlib.c

include $(SOURCE_OFFSET)/sfm_mock/src.mk
include $(SOURCE_OFFSET)/sqlite/src.mk
include $(SOURCE_OFFSET)/zlib/src.mk
include $(SOURCE_OFFSET)/mhsi_test/src.mk
include $(SOURCE_OFFSET)/cunit/code/src.mk

###################
# End of Makefile #
###################
