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
    SYSTEMLOCATOR test suite 0 - Unit Testing

    Change History
    
    Date        Author      Description
    4/5/06      Andy Bolt   Initial version created
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_0_H_
#define SYSTEMLOCATOR_TEST_SUITE_0_H_

void SYSTEMLOCATOR_test_suite_0_add(uint8_t subTestNumber);

/**
 * @brief testBadInitState
 * 
**/
void testBadInitState(void);

/** 
 * @brief testBadInit
 * 
**/
void testBadInit(void);

/**
 * @brief testInitSystemLocator
 * 
**/
void testInitSystemLocator(void);


/**
 * @brief testInValidSystemLocatorHandle
 * 
**/
void testInValidSystemLocatorHandle(void);


/**
 * @brief testTermMultiSystemLocators
 * 
**/
void testTermMultiSystemLocators(void);

/**
 * @brief testReInitialiseLocator
 * 
**/
void testReInitialiseLocator(void);

/**
 * @brief testGetVersionString
 * 
**/
void testGetVersionString(void);

/**
 * @brief testTerminateOverflow
 * 
**/
void  testTerminateOverflow(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_0_H_ */

