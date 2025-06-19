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

include $(SOURCE_OFFSET)/com/nds/core/src.mk

#For Gaudi_orchid project include native/epg code only if FEATURE_JAVAEPG_SUPPORTED_FOR_FUSION is used
ifneq ($(NDS_BUILD_PROJECT), gaudi_orchid)
ifneq ($(EPG_TYPE), cepg)
ifneq (used, $(strip $(FEATURE_JVM_FOR_CMAF_INTERACTIVE_ONLY)))
include $(SOURCE_OFFSET)/com/nds/epg/src.mk
endif

endif
else
ifeq ($(FEATURE_JAVAEPG_SUPPORTED_FOR_FUSION), used)
include $(SOURCE_OFFSET)/com/nds/epg/src.mk
endif
endif

include $(SOURCE_OFFSET)/com/nds/lang/src.mk

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/com_nds.c

ifeq (used, $(strip $(FEATURE_JVM_FOR_CMAF_INTERACTIVE_ONLY)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/nattransportstream.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/videoguard/natvideoguard.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/appbase/natlocator.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/appbase/engineutil.c
endif

###################
# End of Makefile #
###################
