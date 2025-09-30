/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_V2_TEST_H
#define _CMDC_V2_TEST_H

#include "CUnit.h"
#include "Automated.h"

CU_ErrorCode test_v2_cmdc_add_test_suite_client_registration(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_property_related(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_request_configuration(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_filters_configuration(CU_pSuite pSuite);


#endif

