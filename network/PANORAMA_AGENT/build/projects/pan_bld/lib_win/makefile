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
#  File Name    :  makefile
#  Type of file :  makefile
#  Description  :
##############################################################################

# This lib is merely a wrapper that meant to compile Panorama for Fusion and
# the related components

COMPONENT_NAME:=panorama_agent_$(PAN_MK_MW)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk


COMPONENT_CC_OPTIONS_ADD := WIN32

COMPONENT_SOURCE_LIBRARIES:=panorama_agent_server
COMPONENT_SOURCE_LIBRARIES+=diag_log
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=expat
#COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=http2curl

include $(NDS_ROOT)/library.mk
