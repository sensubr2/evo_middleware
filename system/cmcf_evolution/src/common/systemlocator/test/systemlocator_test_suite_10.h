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
    SYSTEMLOCATOR test suite 10 - Unit Testing of new interfaces 
                                  SYSTEMLOCATOR_CompareProperties and
                                  SYSTEMLOCATOR_CloneProperties
    Change History
    
    Date        Author              Description
    6/2/07   Nigel Garbett   Created by renaming test_suite_9.h
*/

#ifndef SYSTEMLOCATOR_TEST_SUITE_10_H_
#define SYSTEMLOCATOR_TEST_SUITE_10_H_

void SYSTEMLOCATOR_test_suite_10_add(uint8_t subTestNumber);

/**
 * test_SYSTEMLOCATOR_verifyLocator for DVB locators 
 **/
void test_SYSTEMLOCATOR_verifyDVBLocator(void);

/**
 * test_SYSTEMLOCATOR_verifyLocator for OIG locators
**/
void test_SYSTEMLOCATOR_verifyOIGLocator(void);

/**
 * test_SYSTEMLOCATOR_verifyLocator for Local object Locators
 **/
void test_SYSTEMLOCATOR_verifyLocalLocator(void);

/**
 * test_SYSTEMLOCATOR_verifyLocator for URI object Locators
**/
void test_SYSTEMLOCATOR_verifyURILocator(void);

/**
 * test_SYSTEMLOCATOR_verifyLocator for XSI locators
**/
void test_SYSTEMLOCATOR_verifyXSILocator(void);

/**
 * test_SYSTEMLOCATOR_verifyLocator for XSI2 locators
**/
void test_SYSTEMLOCATOR_verifyXSI2Locator(void);

/**
 * test Compare locators for no common parameters 
**/
void test_SYSTEMLOCATOR_verifyNoCommonParameters(void);

#endif /* SYSTEMLOCATOR_TEST_SUITE_10_H_ */

