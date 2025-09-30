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
    SYSTEMLOCATOR test suite 8 - GENERIC API function testing

    Change History
    
    Date        Author      Description
    4/5/06      Andy Bolt   Initial version created
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_8_H_
#define SYSTEMLOCATOR_TEST_SUITE_8_H_

void SYSTEMLOCATOR_test_suite_8_add(uint8_t subTestNumber);

/**
 * test1: try to delete an invalid handle
**/
void GENERIC_test1(void);

/**
 * test2: try to get/set from an invalid handle
**/
void GENERIC_test2(void);

/**
 * test4: test SYSTEMLOCATOR_GetType()
**/
void GENERIC_test4(void);

/**
 * test5: test SYSTEMLOCATOR_GetProtocol()
**/
void GENERIC_test5(void);

/**
 * test nullParamTests()
**/
void GENERIC_nullParamTests(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_8_H_ */

