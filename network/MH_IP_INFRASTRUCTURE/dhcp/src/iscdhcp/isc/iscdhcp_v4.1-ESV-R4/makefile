#############################################################################
#  Copyright (c) 2006-2012  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :  
#  Type of file :  makefile
#  Description  :  Script to compile information_services HTTP library component C 
#                  sources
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################

COMPONENT_NAME:=dhcp_iscdhcp


include src.mk




COMPONENT_CC_DEFINES := 

#Remap assert function
COMPONENT_CC_DEFINES += assert=iscdhcp_assert

#Remap abort function
COMPONENT_CC_DEFINES += abort=iscdhcp_abort

#Memory remapping to MEMMAN functions
COMPONENT_CC_DEFINES += malloc=iscdhcp_malloc
COMPONENT_CC_DEFINES += calloc=iscdhcp_calloc
COMPONENT_CC_DEFINES += realloc=iscdhcp_realloc
COMPONENT_CC_DEFINES += free=iscdhcp_free

#traces remapping to DIAG functions
COMPONENT_CC_DEFINES += log_fatal=iscdhcp_log_fatal
COMPONENT_CC_DEFINES += log_error=iscdhcp_log_error
COMPONENT_CC_DEFINES += log_info=iscdhcp_log_info
COMPONENT_CC_DEFINES += log_debug=iscdhcp_log_debug

#DEACTIVATE MINIRES
COMPONENT_CC_DEFINES += DHCP_DEACTIVATE_MINIRES

#MD5 block config, if one is commented comment all.
#COMPONENT_CC_DEFINES += USE_SYSTEMUTIL_MD5
#COMPONENT_CC_DEFINES += MD5_Init=dhcp_MD5_Init
#COMPONENT_CC_DEFINES += MD5_Final=dhcp_MD5_Final
#COMPONENT_CC_DEFINES += MD5_Update=dhcp_MD5_Update

#Use SYSTEMTIME instead of classic linux time functions
#COMPONENT_CC_DEFINES += USE_SYSTEMTIME

#Allow __WIN32 and WIN32 flags
#COMPONENT_CC_DEFINES += DHCP_ALLOW_WIN32_FLAGS

#ifeq "$(findstring NDS_INTEL_X86_NATIVE,$(NDS_PLATFORM))" "NDS_INTEL_X86_NATIVE"
#COMPONENT_CC_DEFINES += DHCP_X86_NATIVE
#endif




COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/src/libc/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/src/dhcp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/src/iscdhcp/isc/iscdhcp_v4.1-ESV-R4/inc   
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/src/iscdhcp/isc/iscdhcp_v4.1-ESV-R4/inc/dst 
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/src/iscdhcp/isc/iscdhcp_v4.1-ESV-R4/inc/includes
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/src/iscdhcp/isc/iscdhcp_v4.1-ESV-R4/inc/iscdhcp_helpers 
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc 	

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/inc 	
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/api_4_0/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FOS_INC

COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/FOS_INC/nds

include $(COMPONENTS_DIR)/dhcp/src/libraries.mk

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
