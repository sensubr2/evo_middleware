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
#  File Name    :  xp_tu_src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling xp tests
#
##############################################################################


# Component source files
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/servmon/code/test_hdtvapi.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/servmon/code/test_res_mang.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/dvbsi/code/test_eitevent.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/treck/code/test_nw_dev_selection.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/servmon/code/test_context.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/hnsm/server/test_hnsm_srv_transfer.c

ifeq ($(FEATURE_VOICE_RECOGNITION),used)
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/asr/code/test_audio_data_source.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/asr/code/test_vad_opusadpcm.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/asr/code/test_api_voice_recog.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/asr/code/test_voicesessionmgr.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/asr/code/test_voicesession.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/asr/code/test_voicedatabuffer.c
COMPONENT_C_FILES += ../../../core_4_0/xp_tests/unit/asr/code/test_voicerf4cemgr.c
endif

###################
# End of Makefile #
###################
