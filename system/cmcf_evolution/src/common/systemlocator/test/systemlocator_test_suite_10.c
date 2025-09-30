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
    6/2/07   Nigel Garbett   Created by renaming test_suite_9.c

*/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <CUnit.h>
#include <unistd.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */

#include "system_common.h"

#include "diag_log.h"
#include "memman_api.h"
#include "systemlocator.h"
#include "systemlocator_test_common.h"
#include "systemlocator_uri.h"
#include "systemlocator_internal.h"
#include "systemlocator_test_suite_10.h"

#define TEST1() do {(void) CU_add_test(pTestSuite10, "UNIT: test DVB Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyDVBLocator);} while(0)
#define TEST2() do {(void) CU_add_test(pTestSuite10, "UNIT: test OIG Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyOIGLocator);} while(0)
#define TEST3() do {(void) CU_add_test(pTestSuite10, "UNIT: test Local Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyLocalLocator);} while(0)
#define TEST4() do {(void) CU_add_test(pTestSuite10, "UNIT: test URI Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyURILocator);} while(0)
#define TEST5() do {(void) CU_add_test(pTestSuite10, "UNIT: test XSI Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyXSILocator);} while(0)
#define TEST6() do {(void) CU_add_test(pTestSuite10, "UNIT: test XSI2 Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyXSI2Locator);} while(0)
#define TEST7() do {(void) CU_add_test(pTestSuite10, "UNIT: test Compare with no matching parameters()", test_SYSTEMLOCATOR_verifyNoCommonParameters);} while(0)

/**
  * @Brief
  * @if REQPRO
  *     \xmlonly
  *  <TestDescription name="UNIT: test DVB Locator Clone and Compare()" function="test_SYSTEMLOCATOR_verifyDVBLocator"/>
  *  <TestDescription name="UNIT: test OIG Locator Clone and Compare()" function="test_SYSTEMLOCATOR_verifyOIGLocator"/>
  *  <TestDescription name="UNIT: test Local Locator Clone and Compare()" function="test_SYSTEMLOCATOR_verifyLocalLocator"/>
  *  <TestDescription name="UNIT: test URI Locator Clone and Compare()" function="test_SYSTEMLOCATOR_verifyURILocator"/>
  *  <TestDescription name="UNIT: test XSI Locator Clone and Compare()" function="test_SYSTEMLOCATOR_verifyXSILocator"/>
  *  <TestDescription name="UNIT: test XSI2 Locator Clone and Compare()" function="test_SYSTEMLOCATOR_verifyXSI2Locator"/>
  *  <TestDescription name="UNIT: test Compare with no matching parameters()" function="test_SYSTEMLOCATOR_verifyNoCommonParameters"/>
  *     \endxmlonly
  * @endif
  */

/* This is required for the Requirement tagging to work correctly */
CU_TestInfo test_array_10[] = {
    { "UNIT: test DVB Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyDVBLocator},
    { "UNIT: test OIG Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyOIGLocator},
    { "UNIT: test Local Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyLocalLocator},
    { "UNIT: test URI Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyURILocator},
    { "UNIT: test XSI Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyXSILocator},
    { "UNIT: test XSI2 Locator Clone and Compare()", test_SYSTEMLOCATOR_verifyXSI2Locator},
    { "UNIT: test Compare with no matching parameters()", test_SYSTEMLOCATOR_verifyNoCommonParameters},
    CU_TEST_INFO_NULL,
};

CU_pSuite pTestSuite10;

/* initialise the Test Suite */
static int SYSTEMLOCATOR_test_suite_10_Init(void)
{
    return(0);
}

/* cleanup the Test Suite */
static int SYSTEMLOCATOR_test_suite_10_Cleanup(void)
{

    return(0);      /* SUCCESS */
}

/**
 * test_SYSTEMLOCATOR_verifyLocator for DVB locators 
 *
 * @brief test_SYSTEMLOCATOR_verifyDVBLocator
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_8
  *  \li \b REQUIREMENTS 193150 193167
  *  @endif
  *
**/
void test_SYSTEMLOCATOR_verifyDVBLocator(void)
{
    int                  retVal = 1;
    bool                 theSame = false;
    SYSTEMLOCATOR_Handle locator1Handle = 0U;
    SYSTEMLOCATOR_Handle locator2Handle = 0U;   
    SYSTEMLOCATOR_Handle locator3Handle = 0U;   
    SYSTEMLOCATOR_Handle locator4Handle = 0U;     
    DIAG_DECLARE_FUNCTION("test_SYSTEMLOCATOR_verifyDVBLocator");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
 

    
    /* create the locators */
    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_DVB, 
                                                              SYSTEMLOCATOR_TYPE_SERVICE_COMPONENTS,
                                                              &locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 1 failed"));
        retVal = 1;           
    }
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_DVB, 
                                                                   SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,
                                                                   &locator2Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 2 failed"));
        retVal = 1;
    }
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_DVB, 
                                                                   SYSTEMLOCATOR_TYPE_CAROUSEL_OBJECT,
                                                                   &locator3Handle))
	  
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 3 failed"));
        retVal = 1;
    }
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_DVB, 
                                                                   SYSTEMLOCATOR_TYPE_SERVICE_COMPONENTS,
                                                                   &locator4Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 4 failed"));
        retVal = 1;
    }    
    /* Populate locator 1 */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, 1UL))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty 1 failed"));
        retVal = 1;
    }
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, 2UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 2 failed"));
        retVal = 1;
    }
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, 3UL))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 3 failed"));
        retVal = 1;
    }
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, 4UL))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 4 failed"));
        retVal = 1;
    }
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty( locator1Handle, SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS, (uint8_t *)"0123456789ABCDEFGHIJKLMN"))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 5 failed"));
        retVal = 1;
    }      
    /* Clone the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneProperties( locator2Handle, 
                                                                        locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CloneProperties handle 1 to handle 2 failed"));
        retVal = 1;
    }
      
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                       
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 PASS TEST failed"));
        retVal = 1;
    }
    else if ( theSame != true)
    {
        /* Comparison failed */
        DIAG_LOG_ERROR(testDiagSegId, ("Comparison failed"));
        retVal = 1;
    }          
    /* Change Source locator - to test compare fail */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, 6UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty handle 1 SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID 6UL failed"));
        retVal = 1;
    } 
    /* Compare the locator contents - SHOULD FAIL */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 FAIL TESTS failed"));
        retVal = 1;
    } 
    /* Test - if comparison succeeded then test has failed*/
    else if ( theSame == true)
    {
        /* Comparison failed */
        DIAG_LOG_ERROR(testDiagSegId, ("Comparison failed"));
        retVal = 1;
    }
    /* Clone the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneProperties( locator3Handle, 
                                                                       locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CloneProperties handle 1 to handle 3 failed"));
        retVal = 1;
    } 
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator3Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 3 PASS TEST failed"));
        retVal = 1;
    }
    else if ( theSame != true)
    {
        /* Comparison failed */
        DIAG_LOG_ERROR(testDiagSegId, ("Comparison failed"));
        retVal = 1;
    }
        /* Clone the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneProperties( locator4Handle, 
                                                                       locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CloneProperties handle 1 to handle 4 failed"));
        retVal = 1;
    } 
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator4Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 4 PASS TEST failed"));
        retVal = 1;
    }
    else if ( theSame != true)
    {
        /* Comparison failed */
        DIAG_LOG_ERROR(testDiagSegId, ("Comparison failed"));
        retVal = 1;
    }
    /* Change destination locator - to test compare fail */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty( locator1Handle, SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS, (uint8_t *)"0123456789ABCDEFGHIJKLM"))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetStringProperty handle 1 no N string failed"));
        retVal = 1;
    } 
    /* Compare the locator 3 contents - SHOULD PASS */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator3Handle, &theSame))                                                                        
    {
       /* If fail then got problem */
       DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 3 FAIL TESTS failed"));
       retVal = 1;
    } 
    /* Test - if comparison succeeded then test has failed*/
    else if ( theSame != true)
    {
        /* Comparison failed */
        DIAG_LOG_ERROR(testDiagSegId, ("Comparison failed"));
        retVal = 1;
    }        
    /* Compare the locator 4 contents - SHOULD FAIL */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator4Handle, &theSame))                                                                        
    {
       /* If fail then got problem */
       DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 4 FAIL TESTS failed"));
       retVal = 1;
    } 
    /* Test - if comparison succeeded then test has failed*/
    else if ( theSame == true)
    {
        /* Comparison failed */
        DIAG_LOG_ERROR(testDiagSegId, ("Comparison failed"));
        retVal = 1;
    } 
    else
    {
       
        /* all tests passed */
        retVal = 0;
    }

    /* Delete test locators */
    (void) SYSTEMLOCATOR_Delete(locator1Handle);
    (void) SYSTEMLOCATOR_Delete(locator2Handle);
    (void) SYSTEMLOCATOR_Delete(locator3Handle);
    (void) SYSTEMLOCATOR_Delete(locator4Handle); 
   
    
    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyDVBLocator PASSED"));
        CU_PASS("suite 10 test_SYSTEMLOCATOR_verifyDVBLocator PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyDVBLocator FAILED"));
        CU_FAIL("suite 10 test_SYSTEMLOCATOR_verifyDVBLocator FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyLocator: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * test_SYSTEMLOCATOR_verifyLocator for OIG locators
 *
 * @brief test_SYSTEMLOCATOR_verifyOIGLocator
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_9
  *  \li \b REQUIREMENTS 193150 193167
  *  @endif
  *
**/
void test_SYSTEMLOCATOR_verifyOIGLocator(void)
{
    int                  retVal = 1;
    bool                 theSame = false;
    SYSTEMLOCATOR_Handle locator1Handle = 0U;
    SYSTEMLOCATOR_Handle locator2Handle = 0U;   
    DIAG_DECLARE_FUNCTION("test_SYSTEMLOCATOR_verifyDVBLocator");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
 

    
    /* create the locators */

    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_OIG, 
                                                              SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM,
                                                              &locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 1 failed"));
        retVal = 1;           
    }    
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_OIG, 
                                                                   SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM,
                                                                   &locator2Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 2 failed"));
        retVal = 1;
    }
    /* Populate locator 1 */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID, 1UL))
    {
	/* If fail then got problem */
	DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty 1 failed"));
	retVal = 1;
    }
    /* Clone the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneProperties( locator2Handle, 
                                                                        locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CloneProperties handle 1 to handle 2 failed"));
        retVal = 1;
    }
      
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                       
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 PASS TEST failed"));
        retVal = 1;
    }
    else if ( theSame != true)
    {
        /* Comparison failed */
        retVal = 1;
    }          
    /* Change Source locator - to test compare fail */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle,SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID , 6UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty handle 1 SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID 6UL failed"));
        retVal = 1;
    } 
    /* Compare the locator contents - SHOULD FAIL */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 FAIL TESTS failed"));
        retVal = 1;
    } 
    /* Test - if comparison succeeded then test has failed*/
    else if ( theSame == true)
    {
        /* Comparison failed */
        retVal = 1;
    }
    else
    {
       
        /* all tests passed */
        retVal = 0;
    }

    /* Delete test locators */
    (void) SYSTEMLOCATOR_Delete(locator1Handle);
    (void) SYSTEMLOCATOR_Delete(locator2Handle);


    
    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyOIGLocator PASSED"));
        CU_PASS("suite 10 test_SYSTEMLOCATOR_verifyDVBLocator PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyOIGLocator FAILED"));
        CU_FAIL("suite 10 test_SYSTEMLOCATOR_verifyDVBLocator FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyLocator: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * test_SYSTEMLOCATOR_verifyLocator for Local object Locators
 *
 * @brief test_SYSTEMLOCATOR_verifyLocalLocator
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_10
  *  \li \b REQUIREMENTS 193148 193150 193167
  *  @endif
  *
**/
void test_SYSTEMLOCATOR_verifyLocalLocator(void)
{
    int                  retVal = 1;
    bool                 theSame = false;
    SYSTEMLOCATOR_Handle locator1Handle = 0U;
    SYSTEMLOCATOR_Handle locator2Handle = 0U;
    DIAG_DECLARE_FUNCTION("test_SYSTEMLOCATOR_verifyDVBLocator");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
 

    
    /* create the locators */
    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_LOCAL, 
                                                              SYSTEMLOCATOR_TYPE_IP_NETWORK_PORT,
                                                              &locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 1 failed"));
        retVal = 1;           
    }  
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_LOCAL, 
                                                                   SYSTEMLOCATOR_TYPE_IP_NETWORK_PORT,
                                                                   &locator2Handle))  
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 2 failed"));
        retVal = 1;
    }
    
    /* Populate locator 1 */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS, 1UL))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS failed"));
        retVal = 1;
    }
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_PORT_ID, 2UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty  SYSTEMLOCATOR_PROPID_I_PORT_ID failed"));
        retVal = 1;
    }
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty( locator1Handle, SYSTEMLOCATOR_PROPID_S_HOST_NAME, (uint8_t *)"ABCDEFGHIJKLMNOPQRSTUVWXYZ0"))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetStringProperty  SYSTEMLOCATOR_PROPID_S_HOST_NAME failed"));
        retVal = 1;
    }

   
    /* Clone the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneProperties( locator2Handle, 
                                                                        locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CloneProperties handle 1 to handle 2 failed"));
        retVal = 1;
    }
      
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                       
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 PASS TEST failed"));
        retVal = 1;
    }
    else if ( theSame != true)
    {
        /* Comparison failed */
        retVal = 1;
    }          
    /* Change Source locator - to test compare fail */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle,SYSTEMLOCATOR_PROPID_I_PORT_ID , 6UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty handle 1 SYSTEMLOCATOR_PROPID_I_PORT_ID 6UL failed"));
        retVal = 1;
    } 
    /* Compare the locator contents - SHOULD FAIL */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 FAIL TESTS failed"));
        retVal = 1;
    } 
    /* Test - if comparison succeeded then test has failed*/
    else if ( theSame == true)
    {
        /* Comparison failed */
        retVal = 1;
    }
    else
    {
       
        /* all tests passed */
        retVal = 0;
    }

    /* Delete test locators */

    (void) SYSTEMLOCATOR_Delete(locator1Handle);
    (void) SYSTEMLOCATOR_Delete(locator2Handle);


    
    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyLocalLocator PASSED"));
        CU_PASS("suite 10 test_SYSTEMLOCATOR_verifyDVBLocator PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyLocalLocator FAILED"));
        CU_FAIL("suite 10 test_SYSTEMLOCATOR_verifyDVBLocator FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyLocalLocator: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * test_SYSTEMLOCATOR_verifyLocator for URI object Locators
 *
 * @brief test_SYSTEMLOCATOR_verifyURILocator

**/
#define MAX_URI_SIZE_TO_TEST (500U)

void test_SYSTEMLOCATOR_verifyURILocator(void)
{
    int                  retVal = 1;
    bool                 theSame = false;
    SYSTEMLOCATOR_Handle locator1Handle = 0U;
    SYSTEMLOCATOR_Handle locator2Handle = 0U;
    const char           test_uri[] =  "THIS IS TO TEST LOCATOR ";
    const char           test_uriFail[] =  "THIS IS TO TEST A LOCATOR FAIL";    
    
    uint8_t *               test_long_uri;
    uint32_t             i;
    
    DIAG_DECLARE_FUNCTION("test_SYSTEMLOCATOR_verifyURILocator");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
 
    
    /* create the locators */
    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_URI, 
                                                              SYSTEMLOCATOR_TYPE_URI_RESOURCE,
                                                              &locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 1 failed"));
        retVal = 1;           
    }    
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_URI, 
                                                                   SYSTEMLOCATOR_TYPE_URI_RESOURCE,
                                                                   &locator2Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 2 failed"));
        retVal = 1;
    }
    
    /* Populate locator 1 */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty( locator1Handle, SYSTEMLOCATOR_PROPID_S_URI, (uint8_t *) test_uri))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetStringProperty  SYSTEMLOCATOR_PROPID_S_HOST_NAME failed"));
        retVal = 1;
    }

   
    /* Clone the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneProperties( locator2Handle, 
                                                                        locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CloneProperties handle 1 to handle 2 failed"));
        retVal = 1;
    }
      
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                       
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 PASS TEST failed"));
        retVal = 1;
    }
    else if ( theSame != true)
    {
        /* Comparison failed */
        retVal = 1;
    }          
    /* Change Source locator - to test compare fail */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty( locator2Handle, SYSTEMLOCATOR_PROPID_S_URI, (uint8_t *)test_uriFail))       
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty handle 2 SYSTEMLOCATOR_PROPID_S_HOST_NAME %s failed", test_uriFail));
        retVal = 1;
    } 
    /* Compare the locator contents - SHOULD FAIL */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("test_SYSTEMLOCATOR_URILocator handle 1 to handle 2 FAIL TESTS failed"));
        retVal = 1;
    } 
    /* Test - if comparison succeeded then test has failed*/
    else if ( theSame == true)
    {
        /* Comparison failed */
        retVal = 1;
    }
    else
    {
       
        /* all tests passed */
        retVal = 0;
    }

    /* Delete test locators */
    (void) SYSTEMLOCATOR_Delete(locator1Handle);
    (void) SYSTEMLOCATOR_Delete(locator2Handle);

    test_long_uri = malloc(MAX_URI_SIZE_TO_TEST + 1U);
    if (test_long_uri != NULL)
    {
        for (i = 0U; i < MAX_URI_SIZE_TO_TEST; i++)
        {
            uint8_t digit = (uint8_t)(i % 10U);
            test_long_uri[i] = digit + (uint8_t)'0';
        }

        test_long_uri[i] = 0U;

        CU_ASSERT_EQUAL(SYSTEMLOCATOR_Create(test_long_uri, &locator1Handle), SYSTEMLOCATOR_STATUS_OK);
        CU_ASSERT_EQUAL(SYSTEMLOCATOR_Delete(locator1Handle), SYSTEMLOCATOR_STATUS_OK);
        free(test_long_uri);
    }
    
    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyURILocator PASSED"));
        CU_PASS("suite 10 test_SYSTEMLOCATOR_verifyDVBLocator PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyURILocator FAILED"));
        CU_FAIL("suite 10 test_SYSTEMLOCATOR_verifyDVBLocator FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyURILocator: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * test_SYSTEMLOCATOR_verifyLocator for XSI locators
 *
 * @brief test_SYSTEMLOCATOR_verifyXSILocator
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_12
  *  \li \b REQUIREMENTS 193150 193167
  *  @endif
  *
**/
void test_SYSTEMLOCATOR_verifyXSILocator(void)
{
    int                  retVal = 1;
    bool                 theSame = false;
    SYSTEMLOCATOR_Handle locator1Handle = 0U;
    SYSTEMLOCATOR_Handle locator2Handle = 0U;   
    SYSTEMLOCATOR_Handle locator3Handle = 0U;   
    DIAG_DECLARE_FUNCTION("test_SYSTEMLOCATOR_verifyXSILocator");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
 


    /* create the locators */
    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_XSI, 
                                                              SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,
                                                              &locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 1 failed"));
        retVal = 1;           
    }   
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_XSI, 
                                                                   SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,
                                                                   &locator2Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 2 failed"));
        retVal = 1;
    }
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_DVB, 
                                                                   SYSTEMLOCATOR_TYPE_PROGRAMME,
                                                                   &locator3Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 3 failed"));
        retVal = 1;
    }
    /* Populate locator 1 */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_SERVICE_KEY, 1UL))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty 1 failed"));
        retVal = 1;
    }
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_EVENT_ID, 3UL))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 3 failed"));
        retVal = 1;
    }
    /* Clone the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneProperties( locator2Handle, 
                                                                        locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CloneProperties handle 1 to handle 2 failed"));
        retVal = 1;
    }
      
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                       
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 PASS TEST failed"));
        retVal = 1;
    }
    else if ( theSame != true)
    {
        /* Comparison failed */
        retVal = 1;
    }          
    /* Change Source locator - to test compare fail */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_SERVICE_KEY, 6UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty handle 1 SYSTEMLOCATOR_PROPID_I_SERVICE_KEY 6UL failed"));
        retVal = 1;
    } 
    /* Compare the locator contents - SHOULD FAIL */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 FAIL TESTS failed"));
        retVal = 1;
    } 
    /* Test - if comparison succeeded then test has failed*/
    else if ( theSame == true)
    {
        /* Comparison failed */
        retVal = 1;
    }
    /* Clone the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneProperties( locator3Handle, 
                                                                       locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CloneProperties handle 1 to handle 3 failed"));
        retVal = 1;
    } 
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator3Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 3 PASS TEST failed"));
        retVal = 1;
    }
    else if ( theSame != true)
    {
        /* Comparison failed */
        retVal = 1;
    }
    /* Change destination locator - to test compare fail */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_EVENT_ID, 9UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty event ID to 9 failed"));
        retVal = 1;
    } 
    /* Compare the locator 3 contents - SHOULD PASS */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator3Handle, &theSame))                                                                        
    {
       /* If fail then got problem */
       DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 3 FAIL TESTS failed"));
       retVal = 1;
    } 
    /* Test - if comparison succeeded then test has failed*/
    else if ( theSame == true)
    {
        /* Comparison failed */
        retVal = 1;
    } 
    else
    {
       
        /* all tests passed */
        retVal = 0;
    }

    /* Delete test locators */
    (void) SYSTEMLOCATOR_Delete(locator1Handle);
    (void) SYSTEMLOCATOR_Delete(locator2Handle);
    (void) SYSTEMLOCATOR_Delete(locator3Handle);
    
    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_test_SYSTEMLOCATOR_verifyXSILocator PASSED"));
        CU_PASS("suite 10 test_SYSTEMLOCATOR_verifyXSILocator PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_test_SYSTEMLOCATOR_verifyXSILocator FAILED"));
        CU_FAIL("suite 10 test_test_SYSTEMLOCATOR_verifyXSILocator FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 10 test_test_SYSTEMLOCATOR_verifyXSILocator: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * test_SYSTEMLOCATOR_verifyLocator for XSI2 locators
 *
 * @brief test_SYSTEMLOCATOR_verifyXSI2Locator
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_13
  *  \li \b REQUIREMENTS 193150 193167
  *  @endif
  *
**/
void test_SYSTEMLOCATOR_verifyXSI2Locator(void)
{
    int                  retVal = 1;
    bool                 theSame = false;
    SYSTEMLOCATOR_Handle locator1Handle = 0U;
    SYSTEMLOCATOR_Handle locator2Handle = 0U;   
    SYSTEMLOCATOR_Handle locator3Handle = 0U;       
    DIAG_DECLARE_FUNCTION("test_SYSTEMLOCATOR_verifyXSI2Locator");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
 

    
    /* create the locators */
    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_XSI2, 
                                                              SYSTEMLOCATOR_TYPE_SERVICE,
                                                              &locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 1 failed"));
        retVal = 1;           
    }  
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_XSI2, 
                                                                   SYSTEMLOCATOR_TYPE_SERVICE,
                                                                   &locator2Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 2 failed"));
        retVal = 1;
    }

    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_XSI, 
                                                                   SYSTEMLOCATOR_TYPE_PROGRAMME,
                                                                   &locator3Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 3 failed"));
        retVal = 1;
    }    
    /* Populate locator 1 */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_SERVICE_KEY, 1UL))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty 1 failed"));
        retVal = 1;
    }
    /* Clone the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneProperties( locator2Handle, 
                                                                        locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CloneProperties handle 1 to handle 2 failed"));
        retVal = 1;
    }
      
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                       
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 PASS TEST failed"));
        retVal = 1;
    }
    else if ( theSame != true)
    {
        /* Comparison failed */
        retVal = 1;
    }          
    /* Change Source locator - to test compare fail */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_SERVICE_KEY, 6UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty handle 1 SYSTEMLOCATOR_PROPID_I_SERVICE_KEY 6UL failed"));
        retVal = 1;
    } 
    /* Compare the locator contents - SHOULD FAIL */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 FAIL TESTS failed"));
        retVal = 1;
    } 
    /* Test - if comparison succeeded then test has failed*/
    else if ( theSame == true)
    {
        /* Comparison failed */
        retVal = 1;
    }
    /* Clone the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneProperties( locator3Handle, 
                                                                       locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CloneProperties handle 1 to handle 3 failed"));
        retVal = 1;
    } 
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator3Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 3 PASS TEST failed"));
        retVal = 1;
    }
    else if ( theSame != true)
    {
        /* Comparison failed */
        retVal = 1;
    }
    /* Change destination locator - to test compare fail */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_SERVICE_KEY, 9UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty Service Key to 9 failed"));
        retVal = 1;
    } 
    /* Compare the locator 3 contents - SHOULD FAIL */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator3Handle, &theSame))                                                                        
    {
       /* If fail then got problem */
       DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 3 FAIL TESTS failed"));
       retVal = 1;
    } 
    /* Test - if comparison succeeded then test has failed*/
    else if ( theSame == true)
    {
        /* Comparison failed */
        retVal = 1;
    }        
    else
    {
       
        /* all tests passed */
        retVal = 0;
    }

    /* Delete test locators */
    (void) SYSTEMLOCATOR_Delete(locator1Handle);
    (void) SYSTEMLOCATOR_Delete(locator2Handle);
    (void) SYSTEMLOCATOR_Delete(locator3Handle);

    
    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_test_SYSTEMLOCATOR_verifyXSI2Locator PASSED"));
        CU_PASS("suite 10 test_SYSTEMLOCATOR_verifyXSILocator PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_test_SYSTEMLOCATOR_verifyXSI2Locator FAILED"));
        CU_FAIL("suite 10 test_test_SYSTEMLOCATOR_verifyXSILocator FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 10 test_test_SYSTEMLOCATOR_verifyXSI2Locator: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * test Compare locators for no common parameters 
 *
 * @brief test_SYSTEMLOCATOR_verifyNoCommonParameters
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_14
  *  \li \b REQUIREMENTS 193167
  *  @endif
  *
**/
void test_SYSTEMLOCATOR_verifyNoCommonParameters(void)
{
    int                  retVal = 1;
    bool                 theSame = false;
    SYSTEMLOCATOR_Handle locator1Handle = 0U;
    SYSTEMLOCATOR_Handle locator2Handle = 0U;   
       
    DIAG_DECLARE_FUNCTION("test_SYSTEMLOCATOR_verifyNoCommonParameters");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
 
   
    /* create the locators */
    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_XSI2, 
                                                              SYSTEMLOCATOR_TYPE_PROGRAMME,
                                                              &locator1Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 1 failed"));
        retVal = 1;           
    }

    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty( SYSTEMLOCATOR_PROTOCOL_XSI, 
                                                                   SYSTEMLOCATOR_TYPE_PROGRAMME,
                                                                   &locator2Handle))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CreateEmpty handle 2 failed"));
        retVal = 1;
    }

        /* Populate locator 1 */
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator1Handle, SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID, 1UL))
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty PROIGRAMME ID failed"));
        retVal = 1;
    }
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator2Handle, SYSTEMLOCATOR_PROPID_I_SERVICE_KEY, 1UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty SERVICE KEY failed"));
        retVal = 1;
    }    
    else if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty( locator2Handle, SYSTEMLOCATOR_PROPID_I_EVENT_ID, 1UL))        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_SetIntegerProperty EVENT ID failed"));
        retVal = 1;
    }        
    /* Compare the locator contents  */
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareProperties(locator1Handle, locator2Handle, &theSame))                                                                        
    {
        /* If fail then got problem */
        DIAG_LOG_ERROR(testDiagSegId, ("SYSTEMLOCATOR_CompareProperties handle 1 to handle 2 FAIL TEST failed"));
        retVal = 1;
    }
    else if ( theSame == true)
    {
        /* Comparison failed */
        retVal = 1;
    }
	else
	{
		/* All tests Passed */
		retVal = 0;
	}


    /* Delete test locators */
    (void) SYSTEMLOCATOR_Delete(locator1Handle);
    (void) SYSTEMLOCATOR_Delete(locator2Handle);

    
    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyNoCommonParameters PASSED"));
        CU_PASS("suite 10 test_SYSTEMLOCATOR_verifyXSILocator PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyNoCommonParameters FAILED"));
        CU_FAIL("suite 10 test_test_SYSTEMLOCATOR_verifyXSILocator FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 10 test_SYSTEMLOCATOR_verifyNoCommonParameters: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

}    



void SYSTEMLOCATOR_test_suite_10_add(uint8_t subTestNumber)
{
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_test_suite_10_add");

    pTestSuite10 = CU_add_suite("SYSTEMLOCATOR test suite 10",
                SYSTEMLOCATOR_test_suite_10_Init, SYSTEMLOCATOR_test_suite_10_Cleanup);

    if (subTestNumber == 0U)
    {
        TEST1();
        TEST2();
        TEST3();  
        TEST4();
        TEST5();        
        TEST6(); 
        TEST7();}
    else
    {
        switch (subTestNumber)
        {
            case 1:
                TEST1();
                break;
            case 2:                
                TEST2();
                break;
            case 3:                
                TEST3();
                break;
            case 4:                
                TEST4();
                break;
            case 5:                
                TEST5();        
                break;
            case 6:                
                TEST6(); 
                break;
            case 7:                
                TEST7(); 
                break;
                
            default:
                DIAG_LOG_INFO(testDiagSegId, ("SSM_test_suite_10_add: bad sub test number"));
                break;
        }
    }
}

