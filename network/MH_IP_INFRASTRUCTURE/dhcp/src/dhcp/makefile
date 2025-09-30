#############################################################################
#  Copyright (c) 2005-2012  : NDS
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

COMPONENTS_DIR := ../../../..

COMPONENT_NAME:=dhcp_api

include src.mk


COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/ncm/inc 
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/src/dhcp/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/src/iscdhcp/isc/iscdhcp_v4.1-ESV-R4/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/src/iscdhcp/isc/iscdhcp_v4.1-ESV-R4/inc/iscdhcp_helpers
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dhcp/src/iscdhcp/isc/iscdhcp_v4.1-ESV-R4/inc/includes
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cmcf_evolution/inc 	
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/api_4_0/inc



include $(COMPONENTS_DIR)/dhcp/src/libraries.mk

include $(NDS_ROOT)/library.mk


###################
# End of makefile #
###################

