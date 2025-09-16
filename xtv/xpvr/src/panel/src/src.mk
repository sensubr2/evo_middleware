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

COMPONENT_C_FILES := pvp_disk.c pvp_fsm.c pvp_gen.c pvp_play.c pvp_live.c pvp_rec.c pvp_vodplay.c dbag.c

ifneq (,$(findstring XTVSER_FEATURE_TRANSCODE_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += pvp_transcode.c
endif

ifneq (,$(findstring XTVSER_FEATURE_TRANSFER_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += pvp_transfer.c
endif

ifneq ($(filter XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT XTVSER_FEATURE_CSTREAMING_SUPPORT ,$(PROJECT_DEFINES)),)
COMPONENT_C_FILES += pvp_cstreaming.c
endif

ifneq (,$(findstring XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += pvp_httpplay.c
endif

ifneq (,$(findstring XTVSER_FEATURE_MEDIA_GATEWAY_SERVER,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += pvp_livehttp.c
COMPONENT_C_FILES += pvp_playhttp.c
endif

ifneq (,$(findstring XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += pvp_livetohorizontal.c
endif

ifneq (,$(findstring XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += pvp_ltohrb_notc.c
endif

ifneq (,$(findstring XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += pvp_cs_playtohor_notc.c
endif
 
ifneq (,$(findstring XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += pvp_abrcontentplay.c
endif

###################
# End of Makefile #
###################
