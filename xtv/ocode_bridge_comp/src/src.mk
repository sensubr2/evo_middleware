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
COMPONENT_C_FILES := bridge.c onc_lib.c oncglue.c nstub.c oproxy.c 
ifneq ($(PROXY), _proxy)
COMPONENT_C_FILES += nx37_gen.c nxt_t048.c nepg_bridge.c nseries.c serialize.c
COMPONENT_C_FILES +=  nbdomapi.c ndeviceman.c nmil_epg_api.c

ifneq (,$(findstring XTVSER_FEATURE_PDL,$(PROJECT_DEFINES)))
	COMPONENT_C_FILES +=  nlist.c nmsp.c noqtp.c
endif
ifneq (,$(findstring XTVSER_CONFIG_XPUSH_ON,$(PROJECT_DEFINES)))
	COMPONENT_C_FILES +=  nxsignup.c
endif
ifneq (,$(findstring XTVSER_CONFIG_IXTV_ON,$(PROJECT_DEFINES)))
	COMPONENT_C_FILES +=  nx37_ixtv.c
endif
ifeq ($(NDS_PROJECT), orchid)
COMPONENT_C_FILES += nxt_t833.c
endif

ifeq ($(NDS_PROJECT), pdl)
COMPONENT_C_FILES += N_PDL_test.c
endif

PREPROCESSED_C_FILES := nstub.c
COMPONENT_C_PREPROCESSOR_SCRIPT = bridge_comparator.pl

endif

###################
# End of Makefile #
###################
