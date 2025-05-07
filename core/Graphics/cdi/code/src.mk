#############################################################################
#  Copyright (c) 2011  : NDS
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
#  Description  :  Script to define C source files for compiling graphics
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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/code/cdi_init.c

include $(SOURCE_OFFSET)cdi/blender/code/src.mk
include $(SOURCE_OFFSET)cdi/blitter/code/src.mk
include $(SOURCE_OFFSET)cdi/surface/code/src.mk
include $(SOURCE_OFFSET)cdi/viewport/code/src.mk

ifeq ($(strip $(FEATURE_3D_UI_ENGINE)), MALI)
include $(SOURCE_OFFSET)cdi/egl/code/src.mk
endif

ifeq ($(strip $(FEATURE_DV3_OPENGL_MULTI_PROC)), used)
include $(SOURCE_OFFSET)cdi/egl/code/src.mk
endif

###################
# End of Makefile #
###################
