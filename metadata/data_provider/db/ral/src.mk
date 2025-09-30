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
#                  Ref Adaptation Layer (RAL)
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

COMPONENT_C_FILES:=src/ral.c
COMPONENT_C_FILES+=src/ral_task.c
COMPONENT_C_FILES+=src/ral_service_list.c
COMPONENT_C_FILES+=src/ral_session_manager.c
COMPONENT_C_FILES+=src/ral_ref_si_request.c
COMPONENT_C_FILES+=src/ral_ref_si_response.c
COMPONENT_C_FILES+=ref_client_api/src/ref_client_api.c
COMPONENT_C_FILES+=ref_client_api/src/ref_client_internal.c
COMPONENT_C_FILES+=ref_client_api/src/ref_client_http_comm.c
COMPONENT_C_FILES+=ref_client_api/src/ref_client_registration.c
COMPONENT_C_FILES+=ref_client_api/src/ref_client_statemachine.c
COMPONENT_C_FILES+=ref_client_api/src/ref_client_request.c
COMPONENT_C_FILES+=ref_client_api/src/ref_client_response.c

###################
# End of Makefile #
###################

