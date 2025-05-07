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

ifeq ($(FEATURE_VOICE_RECOGNITION),used)
COMPONENT_C_FILES+=api_voice_recog.c
COMPONENT_C_FILES+=process_rf4ce_generic_rw.c
COMPONENT_C_FILES+=rdatask.c
COMPONENT_C_FILES+=voicedatabuffer.c
COMPONENT_C_FILES+=audio_data_source.c
COMPONENT_C_FILES+=voicesession.c
COMPONENT_C_FILES+=voicesessionmgr.c
COMPONENT_C_FILES+=voicerf4cemgr.c
COMPONENT_C_FILES+=voice_detector.c
COMPONENT_C_FILES+=vad_opusadpcm.c
ifeq ($(GCC_X86_BUILD), on)
COMPONENT_C_FILES+=vad_stubs.c
endif

COMPONENT_C_FILES+=injector.c

endif

###################
# End of Makefile #
###################
