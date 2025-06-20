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
ifeq (used, $(strip $(FEATURE_CONTENT_PREDICTION)))
COMPONENT_C_FILES += ../../../AppEngine/xp_tests/unit/code/mediaplayer/code/test_prediction.c
endif
###################
# End of Makefile #
###################