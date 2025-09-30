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
COMPONENT_C_FILES += xwifi.c
WIFI_SPRT=0

ifneq (,$(filter WIFI_SUPPORT, $(FUSION_PROFILE_DEFINES)))
WIFI_SPRT=1
endif
ifneq (,$(filter WIFI_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
WIFI_SPRT=1
endif

ifeq ("1", "$(WIFI_SPRT)")
ifneq (STBS, $(findstring STBS, $(NDS_PLATFORM)))
COMPONENT_C_FILES += wifi_handler.c
COMPONENT_C_FILES += wifi_manager.c
COMPONENT_C_FILES += wifi_connect_sm.c
COMPONENT_C_FILES += wifi_ie.c
COMPONENT_C_FILES += wifi_timer.c  
COMPONENT_C_FILES += wifi_event_manager.c

COMPONENT_C_FILES += config/wifi_poll_handler.c

ifeq (WIFI_DONGLE_CELENO, $(findstring WIFI_DONGLE_CELENO, $(COMPONENT_CC_DEFINES)))
COMPONENT_C_FILES += config/wext_celeno/wifi_wext_celeno.c
COMPONENT_C_FILES += config/wext_celeno/wifi_wext_celeno_sm.c
endif

ifeq (WIFI_DONGLE_BROADCOM, $(findstring WIFI_DONGLE_BROADCOM, $(COMPONENT_CC_DEFINES)))
COMPONENT_C_FILES += config/wext_brcm/wifi_wext_brcm.c
COMPONENT_C_FILES += config/wext_brcm/wifi_wext_brcm_sm.c
endif

COMPONENT_C_FILES += eap/wifi_supp_pae_handler.c
COMPONENT_C_FILES += eap/wifi_supp_pae_backend.c
COMPONENT_C_FILES += eap/wifi_supp_be_eapol.c
COMPONENT_C_FILES += eap/wifi_pae.c
COMPONENT_C_FILES += eap/wifi_eap_buf.c
COMPONENT_C_FILES += eap/wifi_wps.c

COMPONENT_C_FILES += enc/wifi_enc.c
COMPONENT_C_FILES += enc/wifi_dh.c
endif
endif


