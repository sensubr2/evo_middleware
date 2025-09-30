COMPONENT_C_FILES+=comp_suites.c

COMPONENT_C_FILES+=get_version/get_version.c

ifneq (,$(filter UMS_PRJ_USE_CDS, $(PROJECT_DEFINES)))
COMPONENT_C_FILES+=ums_cds_if/ums_cds_if_tests.c
COMPONENT_C_FILES+=browsedc/browsedc.c
COMPONENT_C_FILES+=filter/filter.c
COMPONENT_C_FILES+=search/search.c
COMPONENT_C_FILES+=browsemd/browsemd.c
COMPONENT_C_FILES+=handlecdsid/handlecdsId.c
COMPONENT_C_FILES+=destroy_obj/destroy_obj.c
COMPONENT_C_FILES+=getfeaturelist/getfeaturelist.c
COMPONENT_C_FILES+=update_obj/update_obj.c
COMPONENT_C_FILES+=state_variables/state_variables.c
COMPONENT_C_FILES+=getsearchsortcaps/getsearchsortcaps.c
COMPONENT_C_FILES+=vendor_actions/vendor_actions.c
COMPONENT_C_FILES+=update_data/update_data.c
COMPONENT_C_FILES+=multi_types/multi_types.c
COMPONENT_C_FILES+=cont_id/cont_id.c
COMPONENT_C_FILES+=ext_containers/ext_containers.c
COMPONENT_C_FILES+=delete_resource/delete_resource.c
endif

ifneq (,$(filter UMS_PRJ_USE_SRS, $(PROJECT_DEFINES)))
COMPONENT_C_FILES+=create_rec_sched/create_rec_sched.c
COMPONENT_C_FILES+=delete_rec_sched/delete_rec_sched.c
COMPONENT_C_FILES+=record_task/record_task.c
COMPONENT_C_FILES+=srs_browse/srs_browse.c
COMPONENT_C_FILES+=srs_aux_actions/srs_aux_actions.c
COMPONENT_C_FILES+=srs_last_change/srs_last_change.c
COMPONENT_C_FILES+=srs_vendor_st_var/srs_vendor_st_var.c
COMPONENT_C_FILES+=srs_conflicts/srs_conflicts.c
COMPONENT_C_FILES+=srs_last_conflict_change/srs_last_conflict_change.c
COMPONENT_C_FILES+=srs_update_schedule/update_schedule.c
endif

ifneq (,$(filter UMS_PRJ_USE_TRANSFORMS, $(PROJECT_DEFINES)))
COMPONENT_C_FILES+=start_transform/start_transform.c
COMPONENT_C_FILES+=transforms_get_actions/transforms_get_actions.c
COMPONENT_C_FILES+=cancel_transform_task/cancel_transform_task.c
COMPONENT_C_FILES+=transform_status_update/transform_status_update.c
COMPONENT_C_FILES+=transform_vendor_actions/transform_vendor_actions.c
endif

