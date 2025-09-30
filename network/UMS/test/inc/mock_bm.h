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

#ifndef MOCK_BM_H_
#define MOCK_BM_H_

#include "ums_bm.h"



/* Contains all the return statuses for mock BM callback functions */
struct bm_cbs_ret_status
{
    SYSTEM_STATUS start_session_status;
    SYSTEM_STATUS stop_session_status;
    SYSTEM_STATUS is_available_status;
    SYSTEM_STATUS book_by_sched_status;
    SYSTEM_STATUS book_by_time_status;
    SYSTEM_STATUS book_review_buffer_status;
    SYSTEM_STATUS book_by_prog_code_status;
    SYSTEM_STATUS book_series_status;
    SYSTEM_STATUS remove_booking_status;
    SYSTEM_STATUS unsubscribe_series_status;
    SYSTEM_STATUS stop_and_save_status;
    SYSTEM_STATUS resume_recording_status;
    SYSTEM_STATUS unlink_booking_status;
    SYSTEM_STATUS get_conflicts_status;
    SYSTEM_STATUS get_conflict_sess_hdl;
    SYSTEM_STATUS test_conflict_res_status;
    SYSTEM_STATUS commit_conflict_res_status;
    SYSTEM_STATUS ignore_conflict_status;
};

/* Initialise the mock. Set support_book_XXX to true if that type of booking is
 * to be supported */
int mock_bm_init(bool support_book_by_sched,
                 bool support_book_by_time,
                 bool support_book_review_buffer,
                 bool support_book_by_prog,
                 bool support_book_series);

/* Terminate the mock */
int mock_bm_term(void);

/* Defaults all the callback statuses to UMS_STATUS_BM_OK */
void mock_bm_get_cbs_ret_status_ok(struct bm_cbs_ret_status *cbs_status);

/* Sets the callback statuses */
void mock_bm_set_cbs_ret_status(struct bm_cbs_ret_status *cbs_status);

/* Sets the result (UPnP error code) of a booking action and gets the expected
 * BM request arguments */
int mock_bm_set_exp_result(const char *test_suite,
                           const char *test_name,
                           uint32_t upnp_error_code);

/* Sets result of CreateRecordSchedule to be passed back into UMS */
void mock_bm_set_create_result(uint32_t booking_id,
                               uint32_t signup_id);

/* Sets result of X_NDS_/GetRecordTaskConflicts to be passed back into UMS */
void mock_bm_set_get_cnf_result(uint32_t num_bookings,
                                uint32_t *bookings_list);

/* Sets result of X_NDS_TestConflictResolution or X_NDS_CommitConflictResolution
*  to be passed back into UMS */
void mock_bm_set_cnf_resol_result(SYSTEM_STATUS  op_status);

/* Sets result of X_NDS_GetBookingConflictSessionHandle to be passed back into UMS */
void mock_bm_set_get_sess_hdl_result(uint32_t sess_hdl);

#endif /* MOCK_BM_H_ */

