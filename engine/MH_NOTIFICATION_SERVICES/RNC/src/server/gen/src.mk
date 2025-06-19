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
COMPONENT_C_FILES :=
COMPONENT_C_FILES += adptr_mngr.c rnc_msg_server.c rnc_main.c 
COMPONENT_C_FILES += rnc_cfg.c msg_box_db.c msg_box_db_ram.c msg_box_db_dbe.c 
COMPONENT_C_FILES += msg_box_clients.c asn1_plugin.c msg_src.c
COMPONENT_C_FILES += recipient_adptr.c forwarder_adptr.c
#####################################

ifeq ($(RNC_DISABLE_SIGNED_MESSAGES), YES)
COMPONENT_CC_DEFINES+=RNC_DISABLE_SIGNED_MESSAGES
endif

ifeq ($(RNC_WITH_CA_VIDEOGUARD), YES)
COMPONENT_C_FILES += rnc2caGetID.c rnc2caGetID_stub.c

#In IVP SUBSCRIBER_ID is used as an unique identifier, also added stubs for VIEWING_CARD_ID and SCMS_ID"
ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENT_C_FILES += rnc2vgcGetCardID_stub.c rnc2vgcGetScmsID_stub.c rnc2vgcGetSubscriberId.c
else
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_C_FILES += rnc2vgcGetCardID.c rnc2vgcGetScmsID.c 
endif
endif
COMPONENT_CC_DEFINES+=RNC_WITH_CA_VIDEOGUARD
endif

ifeq ($(RNC_MK_CFG_USE_DVB_ADAPTOR), YES)
COMPONENT_C_FILES += dvb_adptr.c profile_based_filter.c
COMPONENT_CC_DEFINES+=USE_DVB_ADAPTOR
endif

ifeq ($(RNC_MK_CFG_USE_MW_ADAPTOR), YES)
COMPONENT_CC_DEFINES+=USE_EVO_MW_ADAPTOR
endif

ifeq ($(RNC_MK_CFG_USE_IP_ADAPTOR), YES)
  COMPONENT_CC_DEFINES+=USE_IP_ADAPTOR 
  ### USE_IP_ADAPTOR currently not used
  ifeq ($(RNC_MK_CFG_USE_IP_ADAPTOR_VER),1)
    ##################################################################
    # old protocol V1
    ##################################################################
    COMPONENT_C_FILES += ip_http_get_adpt.c ip_http_ack_adpt.c ip_udp_adpt.c ip_xmpp_adpt.c ip_adptr.c
    COMPONENT_CC_DEFINES+= IP_ADAPTORVER=1 
  else
    ifeq ($(RNC_MK_CFG_USE_IP_ADAPTOR_VER),2)
      ##################################################################
      # new protocol V2
      ##################################################################
      # COMPONENT_C_FILES += xml1_tms_msg.c ip_adptr_V2.c 
      # msg_src_V2.c will be merged to msg_src.c !!!!!!!!!!!!
      ##################################################################
      COMPONENT_CC_DEFINES+= IP_ADAPTORVER=2 
    else
      ### ERROR
    endif
  endif
endif

###################
# End of Makefile #
###################
