/*
    Copyright (c) NDS Limited 2015

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

#ifndef _AVCU_CLIENT_TEST_SUITES_H_
#define _AVCU_CLIENT_TEST_SUITES_H_

#include "avcu_test_common.h"

/* add suite functions */
void AVCU_CLIENT_TEST_addSuite_0(const char *suiteName, int numOfTests, ...);
void AVCU_CLIENT_TEST_addSuite_1(const char *suiteName, int numOfTests, ...);
void AVCU_CLIENT_TEST_addSuite_cdm_0(const char *suiteName, int numOfTests, ...);
void AVCU_CLIENT_TEST_addSuite_cdm_init_term_1(const char *suiteName, int numOfTests, ...);
void AVCU_CLIENT_TEST_addSuite_cdm_create_destroy_decrypter_2(const char *suiteName, int numOfTests, ...);
void AVCU_CLIENT_TEST_addSuite_cdm_generate_key_3(const char *suiteName, int numOfTests, ...);
void AVCU_CLIENT_TEST_addSuite_UnSupportedAPIs(const char *suiteName, int numOfTests, ...);


#endif /* _AVCU_CLIENT_TEST_SUITES_H_ */
