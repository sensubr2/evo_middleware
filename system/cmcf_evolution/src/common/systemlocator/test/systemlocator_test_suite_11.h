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

#ifndef SYSTEMLOCATOR_TEST_SUITE_11_H_
#define SYSTEMLOCATOR_TEST_SUITE_11_H_

void SYSTEMLOCATOR_test_suite_11_add(uint8_t subTestNumber);

/**
 * BCH_test1: create any valid objects 
**/
void BCH_test1(void);

/**
 * BCH_test2: create any valid objects 
**/
void BCH_test2(void);

/**
 * BCH_test3: create any valid objects
**/
void BCH_test3(void);

/**
 * BCH_test4: create any valid objects 
**/
void BCH_test4(void);

/**
 * BCH_test5: check the init functions
**/
void BCH_test5(void);

/**
 * BCH test6: check some functions with invalid parameters
**/
void BCH_test6(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_11_H_ */

