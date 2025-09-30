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

#ifndef SYSTEMLOCATOR_TEST_SUITE_TVA_H_
#define SYSTEMLOCATOR_TEST_SUITE_TVA_H_

void SYSTEMLOCATOR_test_suite_tva_add(uint8_t subTestNumber);

/**
 * TVA: create all valid objects
**/
void TVA_test1(void);

/**
 * TVA: create invalid objects 
**/
void TVA_test2(void);

/**
 * TVA: create all valid objects (multiple threads)
 */
void TVA_test3(void);

/**
 * TVA: create invalid objects (multiple threads) 
**/
void TVA_test4(void);

/**
 * TVA: set valid properties 
**/
void TVA_test5(void);

/**
 * TVA: set invalid properties
**/
void TVA_test6(void);

/**
 * TVA: set valid properties (multiple threads) 
**/
void TVA_test7(void);

/**
 * TVA: set invalid properties (multiple threads) 
**/
void TVA_test8(void);

/**
 * TVA: set illegal string 
**/
void TVA_test9(void);

/**
 * TVA: serialize/deserialize 
**/
void TVA_test10(void);

/**
 * TVA: serialize/deserialize (multiple threads) 
**/
void TVA_test11(void);

/**
 * TVA: locator clone and compare 
**/
void TVA_test12(void);

/**
 * TVA: locator clone and compare (multiple threads)
**/
void TVA_test13 (void);

/**
 * TVA: create locator handle from URI 
**/
void TVA_testCreateHandleFromUri(void);

/**
 * TVA: create locator handle from URI (multiple threads)
**/
void TVA_testCreateHandleFromUriM(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_TVA_H_ */
