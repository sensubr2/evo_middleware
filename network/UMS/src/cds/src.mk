
COMPONENT_C_FILES := interface/ums_cds_if.c \
                     interface/ums_generic_actions.c \
                     interface/ums_scp.c \
                     interface/ums_update_data.c

COMPONENT_C_FILES += core/cds.c \
                     core/cds_feature_list.c \
                     core/cds_st_vars.c \
                     core/cds_ssm.c \
                     core/cds_thread.c \
                     core/cds_containers.c \
                     core/cds_items.c \
                     core/cds_dispatcher.c \
                     core/cds_actions.c \
                     core/cds_dxml.c

ifneq (,$(filter UMS_PRJ_USE_TRANSFORMS, $(UMS_BUILD_OPT) $(PROJECT_DEFINES)))
COMPONENT_C_FILES += core/cds_transforms.c
endif

include src_$(NDS_BUILD_SYSTEM).mk


