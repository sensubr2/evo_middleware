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

COMPONENT_C_FILES := live.c dtune.c record.c vodplay.c

ifneq (,$(findstring XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += pplay.c
else
COMPONENT_C_FILES += play.c	
endif

 ifneq (,$(findstring XTVSER_FEATURE_TRANSCODE_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += transcode.c
endif

ifneq (,$(findstring XTVSER_FEATURE_TRANSFER_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += transfer.c
endif

ifneq (,$(findstring XTVSER_FEATURE_CSTREAMING_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += cstreaming.c
endif

ifneq (,$(findstring XTVSER_FEATURE_MEDIA_GATEWAY_SERVER,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += livehttp.c
COMPONENT_C_FILES += playhttp.c
endif

ifneq (,$(findstring XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += httpplay.c
endif

ifneq (,$(findstring XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += livetohorizontal.c
endif

ifneq (,$(findstring XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += cs_playtohor_notc.c
endif

ifneq (,$(findstring XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += abrcontplay.c
endif

ifneq (,$(findstring XTVSER_FEATURE_HTTP_NONTS_PLAYBACK,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += http_nonts_play.c
endif

ifneq (,$(findstring XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += rb_streaming.c
COMPONENT_C_FILES += rb_retainer.c
endif

ifneq (,$(findstring XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += ltohrb_notc.c
endif

ifneq ($(filter XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT  XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT ,$(PROJECT_DEFINES)),)
COMPONENT_C_FILES += rb_enhanced.c
COMPONENT_C_FILES += rb_cas_enhanced.c
else
COMPONENT_C_FILES += rb.c
COMPONENT_C_FILES += rb_cas.c
endif

ifeq ($(BDL), on) 
COMPONENT_C_FILES += recordBDL.c
endif

###################
# End of Makefile #
###################
