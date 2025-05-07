#############################################################################
#  Copyright (c) 2013  : NDS (Now part of CISCO)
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
#  Description  :  Script to define C source files for compiling ipc client component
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

###SOURCE_OFFSET
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_client_blit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_client_memory.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_client_mgmt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_tl_client.c
ifeq ($(strip $(FEATURE_DV3_OPENGL_MULTI_PROC)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_client_plane.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_client_plane_xegl_stream.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_client_egladapter.c
###Currently window implementation is supported only for OPENGL. TODO: need to support for 2D also
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_client_window.c
endif 
## ADD TEST FILES HERE ####
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/ipc_client_test_process_main.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_unittest_Blit.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_unittest_allsuccess.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_unittest_createGraphicscontext.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_unittest_allocatecontmem.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_unittest_create_client.c
ifeq ($(strip $(FEATURE_DV3_OPENGL_MULTI_PROC)), used)
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)Test/XeglStream/cube_producer1.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)Test/XeglStream/cube_producer2.c
endif 
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)client_api/code/gfx_ipc_unittest_main.c
###################
# End of Makefile #
###################
