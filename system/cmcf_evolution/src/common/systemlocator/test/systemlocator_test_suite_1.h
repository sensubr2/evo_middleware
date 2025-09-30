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
    SYSTEMLOCATOR test suite 1 - DVB protocol testing

    Change History
    
    Date        Author      Description
    3/5/06      Andy Bolt   Initial version created
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_1_H_
#define SYSTEMLOCATOR_TEST_SUITE_1_H_

void SYSTEMLOCATOR_test_suite_1_add(uint8_t subTestNumber);

/**
 * DVB: create all valid objects
**/
void DVB_test1(void);

/**
 * DVB: create invalid objects 
**/
void DVB_test2(void);

/**
 * DVB: create all valid objects (multiple threads)
 */
void DVB_test3(void);

/**
 * DVB: create invalid objects (multiple threads) 
**/
void DVB_test4(void);

/**
 * DVB: set valid properties 
**/
void DVB_test5(void);

/**
 * DVB: set invalid properties
**/
void DVB_test6(void);

/**
 * DVB: set valid properties (multiple threads) 
**/
void DVB_test7(void);

/**
 * DVB: set invalid properties (multiple threads) 
**/
void DVB_test8(void);

/**
 * DVB: set illegal string 
**/
void DVB_test9(void);

/**
 * DVB: serialize/deserialize 
**/
void DVB_test10(void);

/**
 * DVB: serialize/deserialize (multiple threads) 
**/
void DVB_test11(void);

/**
 * DVB: serialize with invalid buffer 
**/
void DVB_test10a(void);

/**
 * DVB: serialize with invalid buffer (multiple threads) 
**/
void DVB_test11a(void);

/**
 * DVB: locator clone and compare 
**/
void DVB_test12(void);

/**
 * DVB: locator clone and compare (multiple threads)
**/
void DVB_test13 (void);


/**
 * DVB: create locator handle from URI 
**/
void DVB_testCreateHandleFromUri(void);

/**
 * DVB: create locator handle from URI (multiple threads)
**/
void DVB_testCreateHandleFromUriM(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_1_H_ */

