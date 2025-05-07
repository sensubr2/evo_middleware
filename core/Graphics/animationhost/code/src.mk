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
#  Description  :  Script to define C source files for compiling graphics component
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
##############################################################################

ifeq ($(strip $(FEATURE_ANIMAGIK)),used)
ifeq ($(strip $(FEATURE_ANIMAGIK_VERSION)), 3)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)animationhost/code/animagikV3.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)animationhost/code/animagikV3D.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)animationhost/code/animagikV2.c
endif
endif

###################
# End of Makefile #
###################
