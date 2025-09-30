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
 *
 * File :        cds_action_support.h
 * Description :
 */

#ifndef CDS_ACTION_SUPPORT_H_
#define CDS_ACTION_SUPPORT_H_

#include "ixml.h"


struct testdata
{
    IXML_Document *doc;
    IXML_Node *node;
};

/** Gets UPnP action request test data from test file.
 *
 *  @param[in] suite_name - test suite name.
 *  @param[in] test_name - test case name.
 *  @param[in] action_name - UPnP action name.
 *  @param[out] t - test data structure containing request.
 *  @ return 0 for success, 1 for fail.
 */
int TH_GetReqTD(const char *suite_name,
                const char *test_name,
                const char *action_name,
                struct testdata *t);

/** Gets UPnP action expected response test data from test file.
 *
 *  @param[in] suite_name - test suite name.
 *  @param[in] test_name - test case name.
 *  @param[in] action_name - UPnP action name.
 *  @param[out] t - test data structure containing expected response.
 *  @param[in] esc_map - array of XML escaped elements.
 *  @param[in] esc_map_len - number of elements in array.
 *  @ return 0 for success, 1 for fail.
 */
int TH_GetRespTD(const char *suite_name,
                 const char *test_name,
                 const char *action_name,
                 struct testdata *t,
                 const char **esc_map,
                 size_t esc_map_len);

/** Frees test data.
 *
 *  @param[in] t - test data structure.
 */
void TH_FreeTD(const struct testdata *t);

#endif /* CDS_ACTION_SUPPORT_H_ */
