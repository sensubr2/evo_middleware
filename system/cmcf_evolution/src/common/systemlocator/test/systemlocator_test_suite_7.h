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
    SYSTEMLOCATOR test suite 7 - BAD PROTOCOL testing

    Change History
    
    Date        Author      Description
    3/5/06      Andy Bolt   Initial version created
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_7_H_
#define SYSTEMLOCATOR_TEST_SUITE_7_H_

void SYSTEMLOCATOR_test_suite_7_add(uint8_t subTestNumber);

/**
 * BADP: create all valid objects
**/
void BADP_test1(void);

/**
 * BADP: create invalid objects 
**/
void BADP_test2(void);

/**
 * BADP: create all valid objects (multiple threads)
 */
void BADP_test3(void);

/**
 * BADP: create invalid objects (multiple threads) 
**/
void BADP_test4(void);

/**
 * BADP: set valid properties 
**/
void BADP_test5(void);

/**
 * BADP: set invalid properties
**/
void BADP_test6(void);

/**
 * BADP: set valid properties (multiple threads) 
**/
void BADP_test7(void);

/**
 * BADP: set invalid properties (multiple threads) 
**/
void BADP_test8(void);

/**
 * BADP: set illegal string 
**/
void BADP_test9(void);

/**
 * BADP: serialize/deserialize 
**/
void BADP_test10(void);

/**
 * BADP: serialize/deserialize (multiple threads) 
**/
void BADP_test11(void);

/**
 * BADP: locator clone and compare 
**/
void BADP_test12(void);

/**
 * BADP: locator clone and compare (multiple threads)
**/
void BADP_test13 (void);

/**
 * BADP: create locator handle from BADP 
**/
void BADP_testCreateHandleFromUri(void);

/**
 * BADP: create locator handle from BADP (multiple threads)
**/
void BADP_testCreateHandleFromUriM(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_7_H_ */

