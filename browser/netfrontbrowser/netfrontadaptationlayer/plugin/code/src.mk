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
#  Author       :  Vinod Kumar Mishra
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
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nfplugin.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_dtvbank.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_ime.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_appman.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_services.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_videoWindow.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_svcenq.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_dbg_console.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_stbinfo.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_pincontrol.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_ivg.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/media/nfp_player.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_pinmanager.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/videoguard/nfp_cainfo.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/ip/nfp_ipconfig.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/vod/nfp_cablevod.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/event/nfp_keyConfigurator.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/event/nfp_sysEventConfigurator.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/util/nfp_keyboard.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_mediafactory.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/util/nfp_sysutil.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_utility.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_tracklist.c

ifeq ($(strip $(FEATURE_CMAF)), used)
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_webintent.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_docvisibility.c
endif

ifeq ($(APP), droid)
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/nfp_unittest.c
endif

COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/graphics/canvas/nfp_canvas.c
COMPONENT_C_FILES+=netfrontadaptationlayer/plugin/code/nds/core/graphics/animagik/nfp_animagik.c

###################
# End of Makefile #
###################
