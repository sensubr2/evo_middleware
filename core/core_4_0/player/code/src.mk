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
COMPONENT_C_FILES:=apiplay.c
COMPONENT_C_FILES+=play.c
COMPONENT_C_FILES+=session.c
COMPONENT_C_FILES+=srm.c

ifeq ($(FEATURE_IP_VOD),used)
ifneq ($(DRIVERS_API),cdi)
COMPONENT_C_FILES+=v_ip_hdi.c
endif
endif

COMPONENT_C_FILES+=vcal_bb.c
ifeq ($(findstring CABLE_VOD_PLAYER_USED,$(COMPONENT_CC_DEFINES)),CABLE_VOD_PLAYER_USED)
COMPONENT_C_FILES+=v_cable.c
endif
COMPONENT_C_FILES+=v_ip_cdi.c

ifeq ($(DRIVERS_API),cdi)
ifeq ($(FEATURE_IP_VOD),used)
COMPONENT_C_FILES+=v_ip.c
else ifeq ($(FEATURE_IP_MS_VOD),used)
COMPONENT_C_FILES+=v_ip.c
endif
endif

ifeq ($(findstring NDS_VOD_CLIENT_USED,$(COMPONENT_CC_DEFINES)),NDS_VOD_CLIENT_USED)
COMPONENT_C_FILES+=vcal_nds.c
endif
COMPONENT_C_FILES+=player_ofsinterface.c
COMPONENT_C_FILES+=player_selectVODservers.c
COMPONENT_C_FILES+=player_serverselection.c
ifeq ($(findstring ENABLE_HTTP_PLAYER,$(COMPONENT_CC_DEFINES)),ENABLE_HTTP_PLAYER)
COMPONENT_C_FILES+=httpplyr.c
endif
###################
# End of Makefile #
###################
