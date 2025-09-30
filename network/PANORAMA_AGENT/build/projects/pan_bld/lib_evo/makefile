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

# This lib is merely a wrapper that meant to compile Panorama for Evolution and
# the related components

COMPONENT_NAME:=panorama_agent_$(PAN_MK_MW)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

COMPONENT_SOURCE_LIBRARIES:=panorama_agent_server

#COMPONENT_SOURCE_LIBRARIES+=memman_mock
ifeq ($(BUILDING_PROCESS), YES)	
	COMPONENT_SOURCE_LIBRARIES+=memman
	COMPONENT_SOURCE_LIBRARIES+=diag_svr
	COMPONENT_SOURCE_LIBRARIES+=diag_log
	COMPONENT_SOURCE_LIBRARIES+=systemitc
	COMPONENT_SOURCE_LIBRARIES+=systemutil
	COMPONENT_SOURCE_LIBRARIES+=systemconfig
	COMPONENT_SOURCE_LIBRARIES+=dbengine
	COMPONENT_SOURCE_LIBRARIES+=systemalarm
	COMPONENT_SOURCE_LIBRARIES+=systemtime
	COMPONENT_SOURCE_LIBRARIES+=systemstring
	COMPONENT_SOURCE_LIBRARIES+=systemlang
	
	COMPONENT_SOURCE_LIBRARIES+=http
	COMPONENT_SOURCE_LIBRARIES+=ssl
	
	COMPONENT_SOURCE_LIBRARIES+=expat
endif


#COMPONENT_SOURCE_LIBRARIES:=panorama_agent_server
#COMPONENT_SOURCE_LIBRARIES+=memman
##COMPONENT_SOURCE_LIBRARIES+=memman_mock #TODO
##COMPONENT_SOURCE_LIBRARIES+=diag_svr #needed? #TODO
#COMPONENT_SOURCE_LIBRARIES+=diag_log #cmcf
#COMPONENT_SOURCE_LIBRARIES+=systemitc #cmcf
#COMPONENT_SOURCE_LIBRARIES+=systemutil #cmcf
#COMPONENT_SOURCE_LIBRARIES+=systemconfig #cmcf
#COMPONENT_SOURCE_LIBRARIES+=dbengine
#COMPONENT_SOURCE_LIBRARIES+=systemalarm #needed for dbengine
#COMPONENT_SOURCE_LIBRARIES+=systemtime #cmcf
#COMPONENT_SOURCE_LIBRARIES+=expat
#COMPONENT_SOURCE_LIBRARIES+=http
#COMPONENT_SOURCE_LIBRARIES+=ssl #will use openSSL #TODO
##COMPONENT_SOURCE_LIBRARIES+=httpserver #will use EMM 

include $(NDS_ROOT)/library.mk
