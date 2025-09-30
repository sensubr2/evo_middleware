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
    SYSTEMLOCATOR test suite 6 - URI PROTOCOL testing

    Change History
    
    Date        Author      Description
    3/5/06      Andy Bolt   Initial version created
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_6_H_
#define SYSTEMLOCATOR_TEST_SUITE_6_H_

void SYSTEMLOCATOR_test_suite_6_add(uint8_t subTestNumber);

/**
 * URI: create all valid objects
**/
void URI_test1(void);

/**
 * URI: create invalid objects 
**/
void URI_test2(void);

/**
 * URI: create all valid objects (multiple threads)
 */
void URI_test3(void);

/**
 * URI: create invalid objects (multiple threads) 
**/
void URI_test4(void);

/**
 * URI: set valid properties 
**/
void URI_test5(void);

/**
 * URI: set invalid properties
**/
void URI_test6(void);

/**
 * URI: set valid properties (multiple threads) 
**/
void URI_test7(void);

/**
 * URI: set invalid properties (multiple threads) 
**/
void URI_test8(void);

/**
 * URI: set illegal string 
**/
void URI_test9(void);

/**
 * URI: serialize/deserialize 
**/
void URI_test10(void);

/**
 * URI: serialize/deserialize (multiple threads) 
**/
void URI_test11(void);

/**
 * URI: locator clone and compare 
**/
void URI_test12(void);

/**
 * URI: locator clone and compare (multiple threads)
**/
void URI_test13 (void);

/**
 * URI: create locator handle from URI 
**/
void URI_testCreateHandleFromUri(void);

/**
 * URI: create locator handle from URI (multiple threads)
**/
void URI_testCreateHandleFromUriM(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_6_H_ */

