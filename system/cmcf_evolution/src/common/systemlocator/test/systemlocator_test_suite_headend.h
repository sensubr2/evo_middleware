/*
    Copyright (c) NDS Limited 2010
     
    P R O P R I E T A R Y & C O N F I D E N T I A L
     
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_HEADEND_H_
#define SYSTEMLOCATOR_TEST_SUITE_HEADEND_H_

void SYSTEMLOCATOR_test_suite_headend_add(uint8_t subTestNumber);

/**
 * HEADEND: create all valid objects
**/
void HEADEND_test1(void);

/**
 * HEADEND: create invalid objects 
**/
void HEADEND_test2(void);

/**
 * HEADEND: create all valid objects (multiple threads)
 */
void HEADEND_test3(void);

/**
 * HEADEND: create invalid objects (multiple threads) 
**/
void HEADEND_test4(void);

/**
 * HEADEND: set valid properties 
**/
void HEADEND_test5(void);

/**
 * HEADEND: set invalid properties
**/
void HEADEND_test6(void);

/**
 * HEADEND: set valid properties (multiple threads) 
**/
void HEADEND_test7(void);

/**
 * HEADEND: set invalid properties (multiple threads) 
**/
void HEADEND_test8(void);

/**
 * HEADEND: set illegal string 
**/
void HEADEND_test9(void);

/**
 * HEADEND: serialize/deserialize 
**/
void HEADEND_test10(void);

/**
 * HEADEND: serialize/deserialize (multiple threads) 
**/
void HEADEND_test11(void);

/**
 * HEADEND: locator clone and compare 
**/
void HEADEND_test12(void);

/**
 * HEADEND: locator clone and compare (multiple threads)
**/
void HEADEND_test13 (void);

/**
 * HEADEND: create locator handle from URI 
**/
void HEADEND_testCreateHandleFromUri(void);

/**
 * HEADEND: create locator handle from URI (multiple threads)
**/
void HEADEND_testCreateHandleFromUriM(void);


#endif /* SYSTEMLOCATOR_TEST_SUITE_HEADEND_H_ */
