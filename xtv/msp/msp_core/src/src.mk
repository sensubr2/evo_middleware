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
#  COMPONENT_C_FILES    Exported list of ".c" & ".cpp" files to be compiled,
#                       including relative path
#
##############################################################################

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_C_FILES := cdownloadsession_dp.cpp cmediasession.cpp cmediasessioncontext.cpp
COMPONENT_C_FILES += cmediasessioncontextmgr.cpp  cmediasessioneventmgr_dp.cpp  cmediasessionfactory.cpp
COMPONENT_C_FILES += cmediasessionmgr_dp.cpp cmediasessionnotificationmgr.cpp cmediasessionview_dp.cpp
COMPONENT_C_FILES += cmediasessionviewmgr.cpp cmsphelper_dp.cpp cnotifyclient.cpp msp.cpp mspif.cpp
COMPONENT_C_FILES += cmediasessionscheduler.cpp cmediasessionalarmmgr.cpp cmediasessioncahelper.cpp
COMPONENT_C_FILES += cmediasessionnwmonitor.cpp 
else
COMPONENT_C_FILES := cmediasession.cpp cmediasessioncontext.cpp
COMPONENT_C_FILES += cmediasessioncontextmgr.cpp  cmediasessioneventmgr.cpp  cmediasessionfactory.cpp
COMPONENT_C_FILES += cmediasessionmgr.cpp cmediasessionnotificationmgr.cpp cmediasessionview.cpp
COMPONENT_C_FILES += cmediasessionviewmgr.cpp cmsphelper.cpp cnotifyclient.cpp msp.cpp mspif.cpp
COMPONENT_C_FILES += cmediasessionscheduler.cpp cmediasessionalarmmgr.cpp cmediasessioncahelper.cpp
COMPONENT_C_FILES += cmediasessionnwmonitor.cpp 
ifeq ($(FEATURE_IP_PDL), used)
COMPONENT_C_FILES += cdownloadsession.cpp
endif
endif

ifeq ($(FEATURE_SYNC_AND_GO),used)
ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_C_FILES += ctranscodesession_dp.cpp ctransfersession.cpp
else
COMPONENT_C_FILES += ctranscodesession.cpp ctransfersession.cpp
endif
endif

ifeq ($(FEATURE_VOD_DLD_SUPPORT),used)
COMPONENT_C_FILES += cabrvoddldsession_dp.cpp
endif

COMPONENT_C_FILES += msp_version.c


###################
# End of Makefile #
###################
