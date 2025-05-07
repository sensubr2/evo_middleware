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
ifeq ($(SUBTTILE_SUPPORT),used)
COMPONENT_C_FILES:=sdfbctl.c
COMPONENT_C_FILES+=sdfbuff.c
COMPONENT_C_FILES+=stadtcl.c
COMPONENT_C_FILES+=stadtob.c
COMPONENT_C_FILES+=stadtpg.c
COMPONENT_C_FILES+=stadtrg.c
COMPONENT_C_FILES+=stbmmap.c
COMPONENT_C_FILES+=stbmrle.c
COMPONENT_C_FILES+=stdraw.c
COMPONENT_C_FILES+=stdrawob.c
COMPONENT_C_FILES+=stdrawrg.c
COMPONENT_C_FILES+=stgetlin.c
COMPONENT_C_FILES+=stobjutl.c
COMPONENT_C_FILES+=stparcl.c
COMPONENT_C_FILES+=stparob.c
COMPONENT_C_FILES+=stparpg.c
COMPONENT_C_FILES+=stparrg.c
COMPONENT_C_FILES+=ststocl.c
COMPONENT_C_FILES+=ststopg.c
COMPONENT_C_FILES+=ststore.c
COMPONENT_C_FILES+=ststorg.c
COMPONENT_C_FILES+=ststoutl.c
COMPONENT_C_FILES+=sttimers.c
COMPONENT_C_FILES+=subtask.c
ifeq ($(FEATURE_ANDROID_SUPPORT),used)
COMPONENT_C_FILES+=android_stcbwrp.c
else
COMPONENT_C_FILES+=stcbwrp.c
endif
COMPONENT_C_FILES+=ststodp.c
COMPONENT_C_FILES+=stpardp.c
COMPONENT_C_FILES+=stadtdp.c
ifeq ($(FEATURE_SCTE_SUBTITLES),used)
COMPONENT_C_FILES+=sctesub_main.c
endif
ifeq ($(FEATURE_TTML_SUBTITLES),used)
COMPONENT_C_FILES+=TTML/cappres_horizontal_subt_player.c
COMPONENT_C_FILES+=TTML/cappres_horizontal_subt_display.c
COMPONENT_C_FILES+=TTML/cappres_init.c
COMPONENT_C_FILES+=TTML/cappres_horizontal_subt_init.c
COMPONENT_C_FILES+=TTML/cappres_horizontal_subt_demux.c
COMPONENT_C_FILES+=TTML/cappres_horizontal_subt_profile_manager.c
COMPONENT_C_FILES+=TTML/cappres_horizontal_subt_common.c
COMPONENT_C_FILES+=TTML/slre.c
COMPONENT_C_FILES+=TTML/cwb_array.c
COMPONENT_C_FILES+=TTML/longlong.c
COMPONENT_C_FILES+=TTML/base64_decoder.c
COMPONENT_C_FILES+=TTML/cappres_horizontal_subt_TTML.c
COMPONENT_C_FILES+=TTML/cappres_subt_track_TTML_parser.c
COMPONENT_C_FILES+=TTML/cappres_horizontal_subt_ttml_namespace_parse.c
COMPONENT_C_FILES+=TTML/ttml_if.c
endif
endif
COMPONENT_C_FILES+=stpes.c
###################
# End of Makefile #
###################
