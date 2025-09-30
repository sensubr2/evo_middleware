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
    SYSTEMLOCATOR test suite 2 - XSI PROTOCOL testing

    Change History
    
    Date        Author      Description
    3/5/06      Andy Bolt   Initial version created
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_2_H_
#define SYSTEMLOCATOR_TEST_SUITE_2_H_

void SYSTEMLOCATOR_test_suite_2_add(uint8_t subTestNumber);

/**
 * XSI: create all valid objects
**/
void XSI_test1(void);

/**
 * XSI: create invalid objects 
**/
void XSI_test2(void);

/**
 * XSI: create all valid objects (multiple threads)
 */
void XSI_test3(void);

/**
 * XSI: create invalid objects (multiple threads) 
**/
void XSI_test4(void);

/**
 * XSI: set valid properties 
**/
void XSI_test5(void);

/**
 * XSI: set invalid properties
**/
void XSI_test6(void);

/**
 * XSI: set valid properties (multiple threads) 
**/
void XSI_test7(void);

/**
 * XSI: set invalid properties (multiple threads) 
**/
void XSI_test8(void);

/**
 * XSI: set illegal string 
**/
void XSI_test9(void);

/**
 * XSI: serialize/deserialize 
**/
void XSI_test10(void);

/**
 * XSI: serialize/deserialize (multiple threads) 
**/
void XSI_test11(void);

/**
 * XSI: locator clone and compare 
**/
void XSI_test12(void);

/**
 * XSI: locator clone and compare (multiple threads)
**/
void XSI_test13 (void);

/**
 * XSI: create locator handle from URI 
**/
void XSI_testCreateHandleFromUri(void);

/**
 * XSI: create locator handle from URI (multiple threads)
**/
void XSI_testCreateHandleFromUriM(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_2_H_ */

