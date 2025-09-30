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

COMPONENT_NAME:=panorama_test_fusion
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

COMPONENT_C_FILES:=pan_xmlrpc_fusion.c stubs.c http_stubs.c

stubs.c: fusion_stubs_generated.c $(NDS_ROOT)/projects/$(NDS_PROJECT)/pan_bld/fs/NDS/config/fusion_stubs.cfg $(NDS_ROOT)/../test/driver/upc/upc_get_value_test.py $(NDS_ROOT)/../test/driver/upc/upc_set_value_test.py $(NDS_ROOT)/../test/driver/upc/upc_get_multival_fault_test.py 

fusion_stubs_generated.c:tools/gen_fusion_stubs.py tools/stubs_list.py
	PYTHONPATH=${PYTHONPATH}:$(COMPONENTS_DIR)/panorama_test:tools python tools/gen_fusion_stubs.py .

#Generate the fusion_stubs.cfg file with values that has priority 1
$(NDS_ROOT)/projects/$(NDS_PROJECT)/pan_bld/fs/NDS/config/fusion_stubs.cfg:tools/gen_stub_config.py tools/stubs_list.py
	PYTHONPATH=${PYTHONPATH}:$(COMPONENTS_DIR)/panorama_test:$(COMPONENTS_DIR)/panorama_test/fusion:$(shell pwd)/tools python tools/gen_stub_config.py 1 $(NDS_ROOT)/projects/$(NDS_PROJECT)/fs/NDS/config \

$(NDS_ROOT)/../test/driver/upc/upc_get_value_test.py:tools/gen_get_value_test.py $(NDS_ROOT)/../test/driver/upc/upc_template.py $(NDS_ROOT)/../test/driver/upc/upc_params.py
$(NDS_ROOT)/../test/driver/upc/upc_get_value_test.py:tools/gen_get_value_test.py $(NDS_ROOT)/../test/driver/upc/upc_params.py $(NDS_ROOT)/../test/driver/upc/upc_template.py
	PYTHONPATH=${PYTHONPATH}:$(COMPONENTS_DIR)/panorama_test:$(COMPONENTS_DIR)/panorama_test/fusion:$(shell pwd)/tools:$(NDS_ROOT)/../test/driver python tools/gen_get_value_test.py upc.upc_params $(NDS_ROOT)/../test/driver

$(NDS_ROOT)/../test/driver/upc/upc_set_value_test.py:tools/gen_set_value_test_2.py $(NDS_ROOT)/../test/driver/upc/upc_template.py $(NDS_ROOT)/../test/driver/upc/upc_params.py
$(NDS_ROOT)/../test/driver/upc/upc_set_value_test.py:tools/gen_set_value_test_2.py $(NDS_ROOT)/../test/driver/upc/upc_params.py $(NDS_ROOT)/../test/driver/upc/upc_template.py
	PYTHONPATH=${PYTHONPATH}:$(COMPONENTS_DIR)/panorama_test:$(COMPONENTS_DIR)/panorama_test/fusion:$(shell pwd)/tools:$(NDS_ROOT)/../test/driver python tools/gen_set_value_test_2.py upc.upc_params $(NDS_ROOT)/../test/driver

$(NDS_ROOT)/../test/driver/upc/upc_get_multival_fault_test.py:tools/gen_get_multi_value_fault_test.py $(NDS_ROOT)/../test/driver/upc/upc_template.py $(NDS_ROOT)/../test/driver/upc/upc_params.py
$(NDS_ROOT)/../test/driver/upc/upc_get_multival_fault_test.py:tools/gen_get_multi_value_fault_test.py $(NDS_ROOT)/../test/driver/upc/upc_params.py $(NDS_ROOT)/../test/driver/upc/upc_params.py
	PYTHONPATH=${PYTHONPATH}:$(COMPONENTS_DIR)/panorama_test:$(COMPONENTS_DIR)/panorama_test/fusion:$(shell pwd)/tools:$(NDS_ROOT)/../test/driver python tools/gen_get_multi_value_fault_test.py upc.upc_params $(NDS_ROOT)/../test/driver

include $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server/gen/common_defs.mk

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/fusion
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/common
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/common/xmlrpc/xmlrpc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/common/xmlrpc/libxml2/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server/fusion
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/dbengine/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemlocator/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/pcat/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/darwin_spm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/rnc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server/upc/src/gen/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/panorama_agent/src/server/upc/inc/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_platform_components/darwin_prefs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_platform_components/darwin_ofs/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_system_platform_components/darwin_uam/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/pdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/http/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/cmdc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/rmf/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/darwin_platform_components/darwin_pcatp/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/security_services/nagra_ca_kernel/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_resource_management/ssm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/sim/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/comms_services/ncm/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/security_services/vgv/$(NDS_VGV_PROJECT)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/comms_services/ncm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/presentation_services/gfx/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
