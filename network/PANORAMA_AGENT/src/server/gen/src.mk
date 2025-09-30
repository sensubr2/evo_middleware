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

COMPONENT_C_FILES += pan_main.c
COMPONENT_LINT_C_FILES += pan_main.c
COMPONENT_GCOV_C_FILES += pan_main.c
COMPONENT_C_FILES += pan_mt.c
COMPONENT_LINT_C_FILES += pan_mt.c
COMPONENT_GCOV_C_FILES += pan_mt.c
COMPONENT_C_FILES += dcf.c
COMPONENT_LINT_C_FILES += dcf.c
COMPONENT_GCOV_C_FILES += dcf.c
COMPONENT_C_FILES += ftf.c
COMPONENT_LINT_C_FILES += ftf.c
COMPONENT_GCOV_C_FILES += ftf.c
ifeq ($(PAN_MWDS), YES)
COMPONENT_C_FILES += mwds.c
COMPONENT_LINT_C_FILES += mwds.c
COMPONENT_GCOV_C_FILES += mwds.c
COMPONENT_C_FILES += pan_cmd.c
COMPONENT_LINT_C_FILES += pan_cmd.c
COMPONENT_GCOV_C_FILES += pan_cmd.c
endif
ifeq ($(PAN_DB_DS), YES)
COMPONENT_C_FILES += dbds.c
COMPONENT_LINT_C_FILES += dbds.c
COMPONENT_GCOV_C_FILES += dbds.c
endif #PAN_DB_DS
COMPONENT_C_FILES += rpa_man.c
COMPONENT_LINT_C_FILES += rpa_man.c
COMPONENT_GCOV_C_FILES += rpa_man.c
COMPONENT_C_FILES += pan_conf.c
COMPONENT_LINT_C_FILES += pan_conf.c
COMPONENT_GCOV_C_FILES += pan_conf.c
COMPONENT_C_FILES += pan_utils.c
COMPONENT_LINT_C_FILES += pan_utils.c
COMPONENT_GCOV_C_FILES += pan_utils.c
COMPONENT_C_FILES += panos.c
COMPONENT_LINT_C_FILES += panos.c
COMPONENT_GCOV_C_FILES += panos.c
COMPONENT_C_FILES += pan_db.c
COMPONENT_GCOV_C_FILES += pan_db.c
ifeq ($(PAN_MK_DBE_SAMPLER), YES)
COMPONENT_C_FILES += pan_tracker.c
COMPONENT_GCOV_C_FILES += pan_tracker.c
else
COMPONENT_C_FILES += sampler.c
COMPONENT_LINT_C_FILES += sampler.c
COMPONENT_GCOV_C_FILES += sampler.c
endif
ifeq ($(PAN_DYNAMIC_DM), YES)
COMPONENT_C_FILES += pan_dynamic_dm.c
COMPONENT_GCOV_C_FILES += pan_dynamic_dm.c
else
COMPONENT_C_FILES += pan_static_dm.c
COMPONENT_GCOV_C_FILES += pan_static_dm.c
endif
COMPONENT_C_FILES += panDs.c
COMPONENT_GCOV_C_FILES += panDs.c

COMPONENT_C_FILES += panos_common.c



COMPONENT_C_FILES += set.c
COMPONENT_C_FILES += set_port.c
COMPONENT_C_FILES += pan_rnc.c
COMPONENT_GCOV_C_FILES += pan_rnc.c

###################
# End of Makefile #
###################
