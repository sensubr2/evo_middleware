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

LOCAL_MSG:= "************In  rum_files *************"
    $(call WARNING, LOCAL_MSG)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_task.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_protocol.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_service.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_service_helper.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_gfx.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_vnc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_ip.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_fifo.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_config.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rum_ssm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vnc_if.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vnc_debug.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vnc_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vnc_config.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vnc_local_if.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vnc_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vnc_server.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/vnc_task.c
COMPONENT_C_FILES+=rum_version.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/upnp_utils.c

#SUJIT - TILL WE GET SSM in CODE TREE
#COMPONENT_C_FILES+=mock/src/ssm_upnp_stub.c
#COMPONENT_C_FILES+=mock/src/systemutil_xml.c
#COMPONENT_C_FILES+=mock/src/systemutil_err_private.c
#COMPONENT_C_FILES+=mock/src/attr.c
#COMPONENT_C_FILES+=mock/src/document.c
#COMPONENT_C_FILES+=mock/src/element.c
#COMPONENT_C_FILES+=mock/src/ixml_ct.c
#COMPONENT_C_FILES+=mock/src/ixmlmembuf_ct.c
#COMPONENT_C_FILES+=mock/src/ixmlparser.c
#COMPONENT_C_FILES+=mock/src/namedNodeMap.c
#COMPONENT_C_FILES+=mock/src/node.c
#COMPONENT_C_FILES+=mock/src/nodeList.c
#COMPONENT_C_FILES+=mock/src/ssm_upnp_stub.c
#COMPONENT_C_FILES+=mock/src/vnc_stub.c
###################
# End of Makefile #
###################
