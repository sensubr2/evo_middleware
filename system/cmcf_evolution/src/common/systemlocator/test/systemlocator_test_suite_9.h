/*
    Copyright (c) NDS Limited 2006
     
    P R O P R I E T A R Y & C O N F I D E N T I A L
     
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:
    SYSTEMLOCATOR test suite 9 - Unit Testing

    Change History
    
    Date        Author      Description
    31/5/06     Andy Bolt   Created by renaming test_suite_0
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_9_H_
#define SYSTEMLOCATOR_TEST_SUITE_9_H_

void SYSTEMLOCATOR_test_suite_9_add(uint8_t subTestNumber);

/**
 * test_SYSTEMLOCATOR_verifyLocator: test SYSTEMLOCATOR_verifyLocator()
 *
 * @brief test_SYSTEMLOCATOR_verifyLocator
 *
**/
void test_SYSTEMLOCATOR_verifyLocator(void);

/**
 * test nullParamTests()
 *
 * @brief GENERIC_nullParamTests
**/
void GENERIC_URI_nullParamTests(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_9_H_ */

