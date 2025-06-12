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
COMPONENT_C_FILES += extractOverview.c
COMPONENT_C_FILES += extractDeviceInfo.c
COMPONENT_C_FILES += extractCableLink.c
COMPONENT_C_FILES += mock_ngi_overview.c
COMPONENT_C_FILES += mock_ngi_deviceinfo.c
COMPONENT_C_FILES += mock_ngi_cablelink.c
COMPONENT_C_FILES += mock_ngi_device_state_list.c
COMPONENT_C_FILES += mock_ngi_service_state_list.c
COMPONENT_C_FILES += mock_ngi_print.c
COMPONENT_C_FILES += extractWanIpConnection.c
COMPONENT_C_FILES += mock_ngi_wanipconnection.c
COMPONENT_C_FILES += extractWiFi.c
COMPONENT_C_FILES += mock_ngi_wifi.c
COMPONENT_C_FILES += ngi_mock_dynamic_events.c
COMPONENT_C_FILES += ngi_mock_dynamic.c
COMPONENT_C_FILES += mock_ngi_lanhost.c
COMPONENT_C_FILES += extractLanhost.c

