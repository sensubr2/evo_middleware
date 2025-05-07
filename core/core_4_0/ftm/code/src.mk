#############################################################################
#  Copyright (c) 2006  : NDS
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
#  Description  :  List of C sources for ftm module of core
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
COMPONENT_C_FILES+=ftm_fdi.c
COMPONENT_C_FILES+=ftm_ntwk.c
COMPONENT_C_FILES+=ftm_task.c
COMPONENT_C_FILES+=ftm_tspd.c
COMPONENT_C_FILES+=ftm_uc.c
COMPONENT_C_FILES+=ftm_util.c
COMPONENT_C_FILES+=ftm_dbg.c
#COMPONENT_C_FILES+=ftm_sim.c


###################
# End of Makefile #
###################
