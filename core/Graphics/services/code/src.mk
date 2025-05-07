#############################################################################
#  Copyright (c) 2013  : NDS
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
#  Description  :  Script to define C source files for compiling graphics server component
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


COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_interface.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_client_manager.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_blitter.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_gralloc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_cdi_contiguous_memory.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_tl_server.c
ifeq ($(strip $(FEATURE_DV3_OPENGL_MULTI_PROC)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_xegl_plane.c
###Currently window implementation is supported only for OPENGL. TODO: need to support for 2D also
COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_window.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_inproc_client_interface.c
endif

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_stubs.c

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_test_main.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_test_blend.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_test_copy.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_test_fill.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_test_shade.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_test_context.c

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)services/code/gfx_ipc_server_test_allocate.c



###################
# End of Makefile #
###################
