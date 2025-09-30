/*
 * Copyright (c) NDS Limited 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stddef.h>
#include "CUnit.h"

#include "ums_test.h"

/* Include all suites */

#include "get_version/get_version.h" /* Version string */

#ifdef UMS_PRJ_USE_CDS
#include "ums_cds_if/ums_cds_if_tests.h"
#include "browsedc/browsedc.h" /* BrowseDC tests */
#include "filter/filter.h" /* Filter tests */
#include "search/search.h" /* Search tests */
#include "browsemd/browsemd.h" /* BrowseMD tests */
#include "handlecdsid/handlecdsId.h" /* handlecdsid tests */
#include "destroy_obj/destroy_obj.h" /* DestroyObject tests */
#include "getfeaturelist/getfeaturelist.h" /* GetFeatureList tests */
#include "update_obj/update_obj.h" /* UpdateObject tests */
#include "state_variables/state_variables.h" /* State-Variables update tests */
#include "getsearchsortcaps/getsearchsortcaps.h" /* Get Search and Sort Caps tests */
#include "vendor_actions/vendor_actions.h" /* Vendor Specific Action tests */
#include "update_data/update_data.h" /* X_NDS_UpdateDataAvailable tests */
#include "multi_types/multi_types.h" /* multiple container/item types tests */
#include "cont_id/cont_id.h" /* arbitrary container id tests */
#include "ext_containers/ext_containers.h" /* external container tests */
#include "delete_resource/delete_resource.h" /* DeleteResource tests */
#endif

#ifdef UMS_PRJ_USE_SRS
#include "create_rec_sched/create_rec_sched.h"
#include "delete_rec_sched/delete_rec_sched.h"
#include "record_task/record_task.h"
#include "srs_browse/srs_browse.h"
#include "srs_aux_actions/srs_aux_actions.h"
#include "srs_last_change/srs_last_change.h"
#include "srs_vendor_st_var/srs_vendor_st_var.h"
#include "srs_conflicts/srs_conflicts.h"
#include "srs_last_conflict_change/srs_last_conflict_change.h"
#include "srs_update_schedule/update_schedule.h"
#endif

#ifdef UMS_PRJ_USE_TRANSFORMS
#include "start_transform/start_transform.h"
#include "transforms_get_actions/transforms_get_actions.h"
#include "cancel_transform_task/cancel_transform_task.h"
#include "transform_status_update/transform_status_update.h"
#include "transform_vendor_actions/transform_vendor_actions.h"
#endif /* UMS_PRJ_USE_TRANSFORMS */

#include "comp_suites.h"


static const struct CU_SuiteInfo *suites[] =
{
    /* Common tests */
    &get_version,

#ifdef UMS_PRJ_USE_CDS
    /* CDS tests */
    &ums_cds_if,
    &browsedc,
    &filter,
    &search,
    &browsemd,
    &handlecdsid,
    &destroy_obj,
    &getfeaturelist,
    &update_obj,
    &state_variables,
    &getsearchsortcaps,
    &vendor_actions,
    &update_data,
    &multi_types,
    &container_id,
    &external_containers,
    &delete_resource,
#endif

#ifdef UMS_PRJ_USE_SRS
    &create_rec_sched,
    &delete_rec_sched,
    &record_task,
    &srs_browse_rec_sched,
    &srs_aux_actions,
    &srs_last_change,
    &srs_vendor_st_var,
    &srs_conflicts,
    &srs_last_conflict_change,
    &srs_update_schedule,
#endif

#ifdef UMS_PRJ_USE_TRANSFORMS
    &start_transform,
    &transform_get_actions,
    &cancel_transform_task,
    &transform_status_update,
    &transform_vendor_actions,
#endif /* UMS_PRJ_USE_TRANSFORMS */
    NULL
};

const struct CU_SuiteInfo **get_comp_suites(void)
{
    return &suites[0];
}

size_t get_n_comp_suites(void)
{
    return ARRAY_SIZE(suites) - 1u;
}
