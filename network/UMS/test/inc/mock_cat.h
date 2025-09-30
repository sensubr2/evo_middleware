/*
 * Copyright (c) NDS Limited 2012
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

#ifndef MOCK_CAT_H_
#define MOCK_CAT_H_

#include <stdint.h>
#include "ums_cat.h"

/* See mock_cat_set_list_index_fail() below */
#define NO_LIST_INDEX_FAILURE 0xFFFFFFFF

/* Contains all the return statuses for mock CAT callback functions */
struct cat_cbs_ret_status
{
    SYSTEM_STATUS start_session_status;
    SYSTEM_STATUS stop_session_status;
    SYSTEM_STATUS get_booking_info_status;
    SYSTEM_STATUS free_booking_info_status;
    SYSTEM_STATUS get_signup_info_status;
    SYSTEM_STATUS free_signup_info_status;
    SYSTEM_STATUS get_signups_list_status;
    SYSTEM_STATUS get_signup_id_status;
    SYSTEM_STATUS get_bookings_in_signup_status;
    SYSTEM_STATUS free_bookings_in_signup_status;
    SYSTEM_STATUS get_bookings_list_status;
    SYSTEM_STATUS get_booking_id_status;
    SYSTEM_STATUS get_booking_type_status;
    SYSTEM_STATUS free_list_status;
    SYSTEM_STATUS get_updatable_props_status;
    SYSTEM_STATUS free_updatable_props_status;
    SYSTEM_STATUS update_schedule_status;
};

/* Used when creating a list of updated bookings for use with LastChange
 * UMS_CAT_BookingsXXXX functions. If the booking is part of a signup then
 * signup_id should also be defined. */
struct booking_entry
{
    uint32_t booking_id;
    enum UMS_CAT_BookingType booking_type;
    uint32_t signup_id;
};

/* Initialise the mock. cat_db_filename can be NULL if not loading bookings/signups.
 * e.g. when just creating Last Change lists */
int mock_cat_init(char *cat_db_filename);

/* Terminate the mock */
int mock_cat_term(void);

/** Defaults all the callback statuses to UMS_STATUS_CAT_OK */
void mock_cat_get_cbs_ret_status_ok(struct cat_cbs_ret_status *cbs_status);

/** Sets the callback statuses */
void mock_cat_set_cbs_ret_status(struct cat_cbs_ret_status *cbs_status);

/* Sets a callback to fail for a particular list index. The list callbacks
 * such as UMS_CAT_GetBookingId() take a list index and for certain tests we
 * may want the call to fail for a particular list index. After the test has
 * completed disable by calling again with NO_LIST_INDEX_FAILURE. */
void mock_cat_set_list_index_fail(uint32_t fail_index);

/* Sets a flag so that cat_get_updatable_props returns zero properties */
void mock_cat_set_zero_updatable_props(bool flag);

/* Creates a list of bookings for use with LastChange UMS_CAT_BookingsXXXX functions */
UMS_CAT_LIST_HANDLE mock_cat_create_lc_bookings_list(struct booking_entry *bookings,
                                                     uint32_t num_bookings);

/* Creates a list of signups for use with LastChange UMS_CAT_SignupsXXXX functions */
UMS_CAT_LIST_HANDLE mock_cat_create_lc_signups_list(uint32_t *signups,
                                                    uint32_t num_signups);

/* Sets the expected parameters in the update_sch callback to be validated in the mock */
void mock_cat_set_update_sch_exp_params(const struct UMS_CAT_RecSchID *sch_id,
                                        const struct UMS_CAT_Sch_Update *upd_list,
                                        uint32_t upd_list_size);

/* frees the expected parameters set earlier using  mock_cat_set_update_sch_exp_params*/
void mock_cat_free_update_sch_exp_params(void);

/* Sets the expected upnp_error code to be returned in the cat callbacks */
void mock_cat_set_exp_result(uint32_t upnp_err_code);


#endif /* MOCK_CAT_H_ */

