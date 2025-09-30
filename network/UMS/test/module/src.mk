COMPONENT_C_FILES+=mod_suites.c
COMPONENT_C_FILES+=ixml/test_ixml.c
COMPONENT_C_FILES+=dxml/dxml.c
COMPONENT_C_FILES+=bit_array/bit_array.c
COMPONENT_C_FILES+=upnp_err/upnp_err.c
COMPONENT_C_FILES+=fmt_if/fmt_if.c

ifneq (,$(filter UMS_PRJ_USE_CDS, $(PROJECT_DEFINES)))
COMPONENT_C_FILES+=prop_conv/prop_conv.c
COMPONENT_C_FILES+=feature_list/feature_list.c
COMPONENT_C_FILES+=st_vars/st_vars.c
COMPONENT_C_FILES+=cdss_scp/test_cdss_scp.c
COMPONENT_C_FILES+=cdss_scp/test_scp_tree_nav.c
COMPONENT_C_FILES+=containers/containers.c
COMPONENT_C_FILES+=items/items.c
endif

ifneq (,$(filter UMS_PRJ_USE_SRS, $(PROJECT_DEFINES)))
COMPONENT_C_FILES+=conv/mdate.c
endif
