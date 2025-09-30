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
#  Description  :  Script to define C source files for compiling gsa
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

LOCAL_MSG:= "************In  ssm_upnp_files *************"
    $(call WARNING, LOCAL_MSG)

COMPONENT_C_FILES:=ssm_upnp_pthread.c
COMPONENT_C_FILES+=ssm_upnp_xml.c
COMPONENT_C_FILES+=ssm_upnp_dlist.c
COMPONENT_C_FILES+=ssm_upnp_debug.c
COMPONENT_C_FILES+=ssm_upnp_device.c
COMPONENT_C_FILES+=ssm_upnp_client.c
COMPONENT_C_FILES+=ssm_upnp_dm.c
COMPONENT_C_FILES+=ssm_upnp.c
###################
# End of Makefile #
###################
