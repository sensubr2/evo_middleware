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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

ifeq ($(strip $(FEATURE_GAMESENGINE)), used)

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/gamesengine/gamecontroller.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/gamesengine/tiledlayer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/gamesengine/layermanager.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/gamesengine/image.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/gamesengine/sprite.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/gamesengine/animation.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/gamesengine/collision.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/gamesengine/math.c

endif
###################
# End of Makefile #
###################