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

COMPONENT_C_FILES := pcdb.c 
COMPONENT_C_FILES += pcdb_task.c
COMPONENT_C_FILES += pcdbif.c
COMPONENT_C_FILES += pcdbif_pvr.c
COMPONENT_C_FILES += pcdb_search.c 
COMPONENT_C_FILES += pcdb_utils.c 
COMPONENT_C_FILES += pcdb_client.c 
COMPONENT_C_FILES += pcdb_db.c 
COMPONENT_C_FILES += PCDB_updatenotify.c 
COMPONENT_C_FILES += pcdbif_rich_metadata.c
COMPONENT_C_FILES += pcdb_config.c
COMPONENT_C_FILES += pwrap_ctlg.c
COMPONENT_C_FILES += pwrap_client.c
ifeq ($(XTVSER_FEATURE_GROUP_PROP_IN_HDD),used)
COMPONENT_C_FILES += pcdb_group.c
endif
ifeq ($(XTVSER_FEATURE_LIVE_DB_SUPPORT),used)
COMPONENT_C_FILES += pcdb_live.c
COMPONENT_C_FILES += pcdbif_live.c
endif
 
###################
# End of Makefile #
###################
