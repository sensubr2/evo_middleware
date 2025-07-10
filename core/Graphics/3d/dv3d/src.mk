#############################################################################
#  Copyright (c) NDS Limited 2009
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

COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_graphics)/3d/dv3d/templates


COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/Camera.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/dummylock.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/dv3dapi.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/MaliScene.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/MDECore.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/Scene.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/malloc_3d.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/SceneManager.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/ShaderManager.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/SceneManagerFactory.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/dv3d/src/shaderutil.c

###################
# End of Makefile #
###################
