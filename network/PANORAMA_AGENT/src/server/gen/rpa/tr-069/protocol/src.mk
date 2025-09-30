
COMPONENT_C_FILES += dslhome/cwmp_session.c
COMPONENT_C_FILES += dslhome/cwmp_soap_encoder.c
COMPONENT_C_FILES += dslhome/cwmp_params.c
COMPONENT_C_FILES += dslhome/cwmp_rpc_methods.c

COMPONENT_C_FILES += dslhome/main/mt_cwmp.c
COMPONENT_C_FILES += dslhome/main/mt_cwmp_params.c
COMPONENT_C_FILES += dslhome/main/mt_cwmp_params_management_server.c
COMPONENT_C_FILES += dslhome/main/mt_reboot.c
COMPONENT_C_FILES += dslhome/main/mt_cwmp_utils.c


COMPONENT_C_FILES += dslhome/main/mt_req_server.c
COMPONENT_C_FILES += dslhome/main/mt_req_server_$(PAN_MK_CFG_CNR_LIB).c

COMPONENT_C_FILES += dslhome/main/mt_transfer.c
COMPONENT_LINT_C_FILES += dslhome/main/mt_transfer.c
COMPONENT_GCOV_C_FILES += dslhome/main/mt_transfer.c

#add xml lib files:
COMPONENT_C_FILES += xml/rg_xml.c
COMPONENT_C_FILES += xml/xml_parse.c

#add other files:
COMPONENT_C_FILES += util/alloc.c
COMPONENT_C_FILES += util/attrib.c
COMPONENT_C_FILES += util/base64.c
COMPONENT_C_FILES += util/pan_event.c
COMPONENT_C_FILES += util/str.c

#Eric 29/04/10 SSL end

COMPONENT_EXCLUDE_LINT_C_FILES = $(COMPONENT_C_FILES)

###################
# End
