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

#COMPONENT_C_FILES:=framework/general/src/expansiondisk.c
COMPONENT_C_FILES+=framework/general/src/droid_xtv_interface.c
COMPONENT_C_FILES+=framework/general/src/scripts_services.c
COMPONENT_C_FILES+=framework/general/src/utilities.c
COMPONENT_C_FILES+=framework/general/src/xapp_auto.c
COMPONENT_C_FILES+=framework/general/src/xapp_ctlg.c
COMPONENT_C_FILES+=framework/general/src/xapp_deviceman.c
COMPONENT_C_FILES+=framework/general/src/xapp_general.c
COMPONENT_C_FILES+=framework/general/src/xapp_live.c
COMPONENT_C_FILES+=framework/general/src/xapp_series.c
COMPONENT_C_FILES+=framework/general/src/xapp_manualrecording.c

COMPONENT_C_FILES+=framework/general/src/xapp_play.c

COMPONENT_C_FILES+=framework/general/src/xapp_pvr.c
COMPONENT_C_FILES+=framework/general/src/xapp_rb.c
COMPONENT_C_FILES+=framework/general/src/xapp_rcm.c
COMPONENT_C_FILES+=framework/general/src/xapp_sched.c
COMPONENT_C_FILES+=framework/general/src/xapp_setup.c
COMPONENT_C_FILES+=framework/general/src/xapp_util.c
COMPONENT_C_FILES+=framework/general/src/rpc_utils.c
#COMPONENT_C_FILES+=framework/general/src/droid_gsaplugin.c
COMPONENT_C_FILES+=framework/general/src/droid_pcdb.c
COMPONENT_C_FILES+=framework/general/src/droid_dvrlite.c


COMPONENT_C_FILES+=framework/middleware/src/middleware.c
COMPONENT_C_FILES+=framework/middleware/src/tvcorewrapper.c


COMPONENT_C_FILES+=framework/general/src/expansiondisk.c
COMPONENT_C_FILES+=scripts/expansiondisk/scripts_expansiondisk.c
COMPONENT_C_FILES+=scripts/sam/scripts_sam.c
COMPONENT_C_FILES+=scripts/dvrlite/scripts_saferemoval.c
#COMPONENT_C_FILES+=scripts/gsa_pcdb/scripts_pcdbgsaplugin.c
COMPONENT_C_FILES+=scripts/pcdb/scripts_pcdb.c
COMPONENT_C_FILES+=scripts/record_remind/scripts_recordremind.c
COMPONENT_C_FILES+=scripts/xdiag/scripts_xdiag.c
COMPONENT_C_FILES+=scripts/pcdb/scripts_dvrlite.c
COMPONENT_C_FILES+=scripts/bdl_parse/scripts_bdlparse.c

