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

COMPONENT_C_FILES := conflict_session.c conflict_query.c jobs_api.c job.c assigner.c
COMPONENT_C_FILES += rm_api.c resource_factory.c coordinator.c rcm_cfg.c job_factory.c job_private.c
COMPONENT_C_FILES += job_resources.c conflict.c conflict_private.c conflict_factory.c views_manager.c
COMPONENT_C_FILES += fw_obc_views.c resource_uses.c contexts_manager.c watcher.c cm_api.c
COMPONENT_C_FILES += rcm_db_provide.c rcm_internal_db.c
COMPONENT_C_FILES += job_common_vt_funcs.c rcm_fw_utils.c
###################
# End of Makefile #
###################
