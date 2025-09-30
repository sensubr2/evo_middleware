#############################################################################
#  Copyright (c) 2011  : NDS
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
#  Description  :  Script to generate and compile mock
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
##############################################################################
#
# Editable things in this section - 
# See $(NDS_ROOT)/tools/nds/auto_mock/readme.txt for full details

COMPONENT_PREFIX := ml

ORIG_COMPONENT_NAME := httpserver

COMPONENT_INCLUDE_PATHS:= 
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/misc_libraries/httpserver/inc
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/misc_libraries/httpserver/mock/inc

##############################################################################
# To Be Implemented - Leave these alone for now...
#
# MAKE_XML_CFG_FILE := $(CURDIR)/make_xml.cfg
# FILE_HEADER_C_FILE := $(CURDIR)/file_header.c
#
##############################################################################

include $(NDS_ROOT)/tools/nds/auto_mock/mock.mk


