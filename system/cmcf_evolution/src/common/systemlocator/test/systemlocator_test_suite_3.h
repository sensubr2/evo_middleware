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
    SYSTEMLOCATOR test suite 3 - XSI2 PROTOCOL testing

    Change History
    
    Date        Author      Description
    10/5/06      Andy Bolt   Initial version created
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_3_H_
#define SYSTEMLOCATOR_TEST_SUITE_3_H_

void SYSTEMLOCATOR_test_suite_3_add(uint8_t subTestNumber);

/**
 * XSI2: create all valid objects
**/
void XSI2_test1(void);

/**
 * XSI2: create invalid objects 
**/
void XSI2_test2(void);

/**
 * XSI2: create all valid objects (multiple threads)
 */
void XSI2_test3(void);

/**
 * XSI2: create invalid objects (multiple threads) 
**/
void XSI2_test4(void);

/**
 * XSI2: set valid properties 
**/
void XSI2_test5(void);

/**
 * XSI2: set invalid properties
**/
void XSI2_test6(void);

/**
 * XSI2: set valid properties (multiple threads) 
**/
void XSI2_test7(void);

/**
 * XSI2: set invalid properties (multiple threads) 
**/
void XSI2_test8(void);

/**
 * XSI2: set illegal string 
**/
void XSI2_test9(void);

/**
 * XSI2: serialize/deserialize 
**/
void XSI2_test10(void);

/**
 * XSI2: serialize/deserialize (multiple threads) 
**/
void XSI2_test11(void);

/**
 * XSI2: locator clone and compare 
**/
void XSI2_test12(void);

/**
 * XSI2: locator clone and compare (multiple threads)
**/
void XSI2_test13 (void);
/**
 * XSI2: create locator handle from URI 
**/
void XSI2_testCreateHandleFromUri(void);

/**
 * XSI2: create locator handle from URI (multiple threads)
**/
void XSI2_testCreateHandleFromUriM(void);



#endif /* SYSTEMLOCATOR_TEST_SUITE_3_H_ */

