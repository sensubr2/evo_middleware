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
#  Version      :
#  Type of file :  makefile
#  Description  :  thulium gen
#
##############################################################################

PAN_ABS_PATH=$(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server

$(PAN_ABS_PATH)/$(PAN_MK_MW)/pan_params.h:  .FORCE
.FORCE: 
ifeq ($(PAN_MK_MW),mha)
	rm -rf $(PAN_ABS_PATH)/$(PAN_MK_MW)/pan_params.h
	rm -rf $(PAN_ABS_PATH)/$(PAN_MK_MW)/pan_enums.c
	rm -rf $(PAN_ABS_PATH)/$(PAN_MK_MW)/pan_enums.h
ifeq ($(PAN_MK_PROJ), tm)
	python $(PAN_ABS_PATH)/../../thulium-gen/thulium-gen.py -x $(PAN_ABS_PATH)/../../thulium-gen/ZON_DM.xml -o . -t $(PAN_ABS_PATH)/../../thulium-gen/zon_mw_full.tag
	mv ./pan_params.h $(PAN_ABS_PATH)/$(PAN_MK_MW)/pan_params.h
	mv ./pan_enums.h $(PAN_ABS_PATH)/$(PAN_MK_MW)/pan_enums.h
	mv ./tr069_rpa_tables.c $(PAN_ABS_PATH)/proj/tm/tm_tr069_cfg.c
	mv ./dynamic_dm.csv $(PAN_ABS_PATH)/../../inc/config/dynamic_dm.csv
else 
	cp $(PAN_ABS_PATH)/proj/$(PAN_MK_PROJ)/pan_params.h $(PAN_ABS_PATH)/$(PAN_MK_MW)/pan_params.h
	cp $(PAN_ABS_PATH)/proj/$(PAN_MK_PROJ)/pan_enums.c $(PAN_ABS_PATH)/$(PAN_MK_MW)/pan_enums.c
	cp $(PAN_ABS_PATH)/proj/$(PAN_MK_PROJ)/pan_enums.h $(PAN_ABS_PATH)/$(PAN_MK_MW)/pan_enums.h
endif
endif
install:: $(PAN_ABS_PATH)/$(PAN_MK_MW)/pan_params.h


###################
# End of makefile #
###################


