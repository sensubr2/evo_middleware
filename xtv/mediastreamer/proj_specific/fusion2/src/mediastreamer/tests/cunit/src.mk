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

COMPONENT_C_FILES += src/mscunit.c 
COMPONENT_C_FILES += src/helpers.c
COMPONENT_C_FILES += src/ms_record_tests.c
COMPONENT_C_FILES += src/ms_playback_tests.c
COMPONENT_C_FILES += src/ms_rb_tests.c
COMPONENT_C_FILES += src/ms_pdl_tests.c
COMPONENT_C_FILES += src/ms_user_content_playback_tests.c
COMPONENT_C_FILES += src/developer_test.c
COMPONENT_C_FILES += src/ms_live_tests.c
COMPONENT_C_FILES += src/ms_dynamic_tests.c
COMPONENT_C_FILES += src/ms_udp_client_tests.c
COMPONENT_C_FILES += src/ms_abr_tests.c
COMPONENT_C_FILES += src/ms_vertical_hn_tests.c
COMPONENT_C_FILES += src/ms_mediashare_tests.c
COMPONENT_C_FILES += src/ms_dtt_tests.c
COMPONENT_C_FILES += src/ms_local_iptv_live_tests.c
COMPONENT_C_FILES += src/ms_drm_tests.c

ifeq ($(MS_DRM_VIDEOGUARD_SIM), true)
COMPONENT_CC_DEFINES += MS_DRM_VIDEOGUARD_SIM
endif

ifeq ($(MS_MSM_INDEXER_SIM), true)
COMPONENT_CC_DEFINES += MS_MSM_INDEXER_SIM
endif



# interactive related
COMPONENT_C_FILES += src/interactive/interactive.c 
COMPONENT_C_FILES += src/rec_params.c
COMPONENT_C_FILES += src/interactive/msl/soapC.c
COMPONENT_C_FILES += src/interactive/msl/soapServer.c
COMPONENT_C_FILES += src/interactive/msl/soapClient.c
COMPONENT_C_FILES += src/interactive/msl/stdsoap2.c

###################
# End of Makefile #
###################

