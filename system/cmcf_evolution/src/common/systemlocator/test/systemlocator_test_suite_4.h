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
    SYSTEMLOCATOR test suite 4 - OIG PROTOCOL testing

    Change History
    
    Date         Author      Description
    10/5/06      Andy Bolt   Initial version created
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_4_H_
#define SYSTEMLOCATOR_TEST_SUITE_4_H_

void SYSTEMLOCATOR_test_suite_4_add(uint8_t subTestNumber);

/**
 * OIG: create all valid objects
**/
void OIG_test1(void);

/**
 * OIG: create invalid objects 
**/
void OIG_test2(void);

/**
 * OIG: create all valid objects (multiple threads)
 */
void OIG_test3(void);

/**
 * OIG: create invalid objects (multiple threads) 
**/
void OIG_test4(void);

/**
 * OIG: set valid properties 
**/
void OIG_test5(void);

/**
 * OIG: set invalid properties
**/
void OIG_test6(void);

/**
 * OIG: set valid properties (multiple threads) 
**/
void OIG_test7(void);

/**
 * OIG: set invalid properties (multiple threads) 
**/
void OIG_test8(void);

/**
 * OIG: set illegal string 
**/
void OIG_test9(void);

/**
 * OIG: serialize/deserialize 
**/
void OIG_test10(void);

/**
 * OIG: serialize/deserialize (multiple threads) 
**/
void OIG_test11(void);

/**
 * OIG: locator clone and compare 
**/
void OIG_test12(void);

/**
 * OIG: locator clone and compare (multiple threads)
**/
void OIG_test13 (void);

/**
 * OIG: create locator handle from URI 
**/
void OIG_testCreateHandleFromUri(void);

/**
 * OIG: create locator handle from URI (multiple threads)
**/
void OIG_testCreateHandleFromUriM(void);


#endif /* SYSTEMLOCATOR_TEST_SUITE_4_H_ */

