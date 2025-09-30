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
    SYSTEMLOCATOR test suite 5 - LOCAL PROTOCOL testing

    Change History
    
    Date         Author      Description
    10/5/06      Andy Bolt   Initial version created
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_5_H_
#define SYSTEMLOCATOR_TEST_SUITE_5_H_

void SYSTEMLOCATOR_test_suite_5_add(uint8_t subTestNumber);

/**
 * LOCAL: create all valid objects
**/
void LOCAL_test1(void);

/**
 * LOCAL: create invalid objects 
**/
void LOCAL_test2(void);

/**
 * LOCAL: create all valid objects (multiple threads)
 */
void LOCAL_test3(void);

/**
 * LOCAL: create invalid objects (multiple threads) 
**/
void LOCAL_test4(void);

/**
 * LOCAL: set valid properties 
**/
void LOCAL_test5(void);

/**
 * LOCAL: set invalid properties
**/
void LOCAL_test6(void);

/**
 * LOCAL: set valid properties (multiple threads) 
**/
void LOCAL_test7(void);

/**
 * LOCAL: set invalid properties (multiple threads) 
**/
void LOCAL_test8(void);

/**
 * LOCAL: set illegal string 
**/
void LOCAL_test9(void);

/**
 * LOCAL: serialize/deserialize 
**/
void LOCAL_test10(void);

/**
 * LOCAL: serialize/deserialize (multiple threads) 
**/
void LOCAL_test11(void);

/**
 * LOCAL: locator clone and compare 
**/
void LOCAL_test12(void);

/**
 * LOCAL: locator clone and compare (multiple threads)
**/
void LOCAL_test13 (void);

/**
 * LOCAL: create locator handle from URI 
**/
void LOCAL_testCreateHandleFromUri(void);

/**
 * LOCAL: create locator handle from URI (multiple threads)
**/
void LOCAL_testCreateHandleFromUriM(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_5_H_ */

