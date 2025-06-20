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
#  File Name    :  xp_tests_src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling xp tests
#
############################################################################## 
ifeq (used, $(strip $(FEATURE_CONTENT_PREDICTION)))
COMPONENT_C_FILES += $(SOURCE_OFFSET)$(EVO_PROJ_FILE)/AppEngine/code/mediaplayer/code/prediction.c  
endif
 -include $(COMPONENTS_DIR)/AppEngine/xp_tests/unit/xp_tu_src.mk
 

###################
# End of Makefile #
###################
