/*
 * Copyright (c) NDS Limited 2011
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
 *
 * File :        browse_utils.h
 * Description : Contains utility function for constructing browse tests.
 */

#ifndef BROWSE_UTILS_H_
#define BROWSE_UTILS_H_

#include <stdbool.h>
#include <stdint.h>



/* initialises a browse test */
int TH_init_browse_test(const char *test_config,
                        const char *test_db);

/* terminates a browse test */
int TH_term_browse_test(void);

/* Carries out a browse test and compares response with expected result file.
 *
 * To test for negative \p starting_index and \p requested_count pass in #MINUS_ONE */
bool TH_execute_browse_test(const char *test_suite,
                            const char *test_name,
                            bool browsedc,
                            const char *object_id,
                            const char *filter,
                            const char *sort_crit,
                            uint32_t starting_index,
                            uint32_t requested_count,
                            int32_t exp_upnp_err);

#endif /* BROWSE_UTILS_H_ */

