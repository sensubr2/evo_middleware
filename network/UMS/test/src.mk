
COMPONENT_C_FILES+=ums_test_harness.c

COMPONENT_C_FILES+=utils/profile_cfg.c
COMPONENT_C_FILES+=utils/compare_utils.c
COMPONENT_C_FILES+=utils/timeutils.c
COMPONENT_C_FILES+=utils/xml_parse_utils.c
COMPONENT_C_FILES+=xmldiff/xmldiff.c
COMPONENT_C_FILES+=mocks/sysutil_xml/sysutil_xml.c
COMPONENT_C_FILES+=mocks/ssm/ssm_upnp.c
COMPONENT_C_FILES+=utils/xml_utils.c

ifneq (,$(filter UMS_PRJ_USE_CDS, $(PROJECT_DEFINES)))
COMPONENT_C_FILES+=utils/ums_c_mock.c
COMPONENT_C_FILES+=utils/ums_c_test_callbacks.c
COMPONENT_C_FILES+=utils/action_utils.c
COMPONENT_C_FILES+=utils/cds_action_support.c
COMPONENT_C_FILES+=utils/browse_utils.c
COMPONENT_C_FILES+=utils/ums_opt_cds_actions_mock.c
endif

ifneq (,$(filter UMS_PRJ_USE_SRS, $(PROJECT_DEFINES)))
COMPONENT_C_FILES+=mocks/bm/mock_bm.c
COMPONENT_C_FILES+=mocks/cat/mock_cat.c
COMPONENT_C_FILES+=utils/list.c
COMPONENT_C_FILES+=utils/th_thread.c
COMPONENT_C_FILES+=utils/bitops.c
COMPONENT_C_FILES+=utils/convert_utils.c
endif

ifneq (,$(filter UMS_PRJ_USE_TRANSFORMS, $(PROJECT_DEFINES)))
COMPONENT_C_FILES+=utils/ums_transforms_mock.c
endif
