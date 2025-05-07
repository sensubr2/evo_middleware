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
ifeq ($(strip $(DRIVERS_API)), cdi)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)subtitles_fingerprints/code/graphic_object_renderer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)subtitles_fingerprints/code/graphic_object_plane_system.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)subtitles_fingerprints/code/graphic_object_factory.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)subtitles_fingerprints/code/graphic_object_display_proxy.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)subtitles_fingerprints/code/subtitle_manager.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)subtitles_fingerprints/code/cdi_subtitle_fingerprints_interface.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)subtitles_fingerprints/code/cdi_overtfp.c
ifeq ($(strip $(FEATURE_COVERT_FP_EX)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)subtitles_fingerprints/code/cdi_covertFP_interface.c
endif
endif

###################
# End of Makefile #
###################
