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
ifeq ($(DRIVERS_API), cdi)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/blitter/code/blit_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/blitter/code/blit_list.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/blitter/code/cdi_blitter_cap_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/blitter/code/cdi_blit_batch.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/blitter/code/cdi_blitter_hw.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/blitter/code/cdi_blitter_cap_v1.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/blitter/code/cdi_blitOpExecution.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cdi/blitter/code/cdi_blitter_sw.c
endif

###################
# End of Makefile #
###################
