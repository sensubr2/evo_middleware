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

COMPONENT_SOURCE_LIBRARIES:=panorama_agent_server
COMPONENT_SOURCE_LIBRARIES+=systemitc
COMPONENT_SOURCE_LIBRARIES+=systemconfig
COMPONENT_SOURCE_LIBRARIES+=expat
COMPONENT_SOURCE_LIBRARIES+=http2curl
COMPONENT_SOURCE_LIBRARIES+=diag_svr
COMPONENT_SOURCE_LIBRARIES+=systemutil
COMPONENT_SOURCE_LIBRARIES+=diag_log
COMPONENT_SOURCE_LIBRARIES+=memman
COMPONENT_SOURCE_LIBRARIES+=systemtime

#$(NDS_ROOT)/../src/server/native/pan_params.h: $(NDS_ROOT)/../thulium-gen/thulium-gen.py $(NDS_ROOT)/../thulium-gen/ZON_DM.xml $(NDS_ROOT)/../thulium-gen/zon_mw_full.tag
#	$(NDS_ROOT)/python/bin/python $(NDS_ROOT)/../thulium-gen/thulium-gen.py -x $(NDS_ROOT)/../thulium-gen/ZON_DM.xml -o . -t $(NDS_ROOT)/../thulium-gen/zon_mw_full.tag
#	mv ./pan_params.h $(NDS_ROOT)/../src/server/native/pan_params.h
#	mv ./pan_enums.h $(NDS_ROOT)/../src/server/native/pan_enums.h
#	mv ./tr069_rpa_tables.c $(NDS_ROOT)/../src/server/proj/tm/tm_tr069_cfg.c
#	mv ./dynamic_dm.csv $(NDS_ROOT)/../inc/config/dynamic_dm.csv

#install:: $(NDS_ROOT)/../src/server/native/pan_params.h


include $(NDS_ROOT)/library.mk

