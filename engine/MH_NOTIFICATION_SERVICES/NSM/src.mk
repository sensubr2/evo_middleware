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
#  File Name    :  Makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile NSM(Notification Services Manager) component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author: Abhay/Surendar $$Date: 2015/08/03 $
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

LOCAL_MSG:= "************In  NSM files *************"
    $(call WARNING, LOCAL_MSG)

ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
ifeq ($(APP), NSM)
COMPONENT_C_FILES+=src/server/nsm_server.c
COMPONENT_C_FILES+=src/nsm_xmpp_server.c
COMPONENT_C_FILES+=src/nsm_utils.c
else
COMPONENT_C_FILES+=src/client/nsm_client.c
endif
endif

###################
# End of Makefile #
###################
