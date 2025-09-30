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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/NetFrontConfig.c
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/NetfrontEng.c
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/NetfrontEZBcallback.c
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/NetfrontInit.c
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/Netfronttimer.c
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/netfronteventhandler.c
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/sgw.c
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/nfutil.c
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/debughelper.c
ifneq ($(strip $(MHDK_STBS)), used)
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/nfcfg.c
else
COMPONENT_C_FILES+=../core_4_0/mhdk_stbs/code/src/netfront_sim/nfSimConfig.c
endif
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/nfcookies.c
COMPONENT_C_FILES+=netfrontadaptationlayer/application/code/nfdebug.c
###################
# End of Makefile #
###################
