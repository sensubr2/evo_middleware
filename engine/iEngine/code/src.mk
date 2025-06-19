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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

ifeq ($(strip $(FEATURE_XMLDOM_PARSER)), used)
include $(SOURCE_OFFSET)ixml/code/src.mk
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)api_ieng.c

ifneq ($(strip $(FEATURE_BDOM)), unused)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bdom.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)dataobj.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)iengine.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)iengtask.c

ifneq ($(strip $(FEATURE_IVG)), unused)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ivg.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)soc_impl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)vod_int.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)vod_stub.c  
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appsign.c  
COMPONENT_C_FILES+=$(SOURCE_OFFSET)x509.c  
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appdebug.c

ifeq ($(strip $(FEATURE_XMLDOM_PARSER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xmldom.c
endif

ifeq ($(strip $(FEATURE_GRAPHICS_DV2)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)davinci.c
endif

ifeq ($(APP), droid)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)droidlogmessenger.c
endif

###################
# End of Makefile #
###################
