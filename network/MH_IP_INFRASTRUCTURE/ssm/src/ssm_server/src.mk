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
#  Author       :  Tim J Maltby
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
##############################################################################

COMPONENT_C_FILES+=ssm_server_search.c
COMPONENT_C_FILES+=ssm_server.c
COMPONENT_C_FILES+=ssm_server_componentrecords.c
COMPONENT_C_FILES+=ssm_pthread.c
#COMPONENT_C_FILES+=../ssm_version.c
#ifeq '$(findstring FUSION_HOME_NETWORK_SUPPORTED,$(FUSION_PROFILE_DEFINES))' 'FUSION_HOME_NETWORK_SUPPORTED'
#COMPONENT_C_FILES+=ssm_server_upnp_ipc.c
#COMPONENT_C_FILES+=ssm_server_upnp_client_ipc.c
#COMPONENT_C_FILES+=ssm_server_upnp_device_ipc.c
#endif

###################
# End of Makefile #
###################
