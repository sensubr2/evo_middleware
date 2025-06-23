/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :  app list unit test
*  File Name           :  applist_cut.c
*  Author              :  Venkata Narni
*  Originated          :
*
*  Description         :  unit test for app list releated functions.
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:    $$Date:    $
*
******************************************************************************/


#include <stdio.h>
#include "CUnit.h"
#include "Automated.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"

#include "api_cmm.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "appmgrevent.h"

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
/* For prototype of debugmessage() */
#include "applog.h"

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_dlist.h"
#include "appinfo.h"
#include "applist.h"

#ifdef FEATURE_MULTI_PROC_SYSTEM
#define IGNORE_DEFAULT_APP
#endif


uint8_t is_first = 110;
int8_t nodeget_count = 51;

static int CUnit_applist_init_suite( void );
static int CUnit_applist_clean_suite( void );

static void Cunit_AppList_TestSuite( void );

static void CUTest_AppListInit( void );
static void CUTest_APPMGR_ListGetNumberOfApplications( void );
static void CUTest_APPMGR_ListAddNumOfApplications ( void );
static void CUTest_APPMGR_ListAddApplication ( void );
static void CUTest_APPMGR_ListRemoveApplication ( void );
static void CUTest_APPMGR_ListGetApplication ( void );
static void CUTest_APPMGR_ListGetApplicationByIndex ( void );
static void CUTest_APPMGR_ListGetAppHandles ( void );
static void CUTest_APPMGR_SetApplicationVisibility ( void );
static void CUTest_APPMGR_SetApplicationState ( void );
static void CUTest_APPMGR_SetApplicationFocus ( void );
static void CUTest_APPMGR_GetFocusedApplication ( void );
static void CUTest_APPMGR_GetApplicationState ( void );
static void CUTest_APPMGR_Application_HasFocus ( void );
static void CUTest_APPMGR_ListGetNumberOfLaunchRequestIds ( void );
static void CUTest_APPMGR_ListAddRequestId ( void );
static void CUTest_APPMGR_ListGetRequestId( void );
static void CUTest_APPMGR_ListFindApplication(void);
static void CUTest_APPMGR_ListUpdateApplication(void);

    
void CUNIT_Test_AppList( void );

static int CUnit_applist_init_suite( void )
{
    return ( 0 );
}

static int CUnit_applist_clean_suite( void )
{
    return ( 0 );
}

void CUNIT_Test_AppList( void )
{
    /*for console mode*/
	CU_initialize_registry();
    Cunit_AppList_TestSuite();
	CU_set_output_filename("applist");
	CU_automated_run_tests();
	CU_list_tests_to_file();
}


static void Cunit_AppList_TestSuite( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "AppList-UT", CUnit_applist_init_suite, CUnit_applist_clean_suite );
    
    /* Order should be same, as the test results are dependent */
    test_handle  = CU_add_test( suite_handle, "Test_AppListInit", CUTest_AppListInit );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListAddNumOfApplications", CUTest_APPMGR_ListAddNumOfApplications );
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListAddApplication", CUTest_APPMGR_ListAddApplication );
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListGetNumberOfApplications", CUTest_APPMGR_ListGetNumberOfApplications );
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListRemoveApplication", CUTest_APPMGR_ListRemoveApplication );
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListGetApplication", CUTest_APPMGR_ListGetApplication );
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListGetApplicationByIndex", CUTest_APPMGR_ListGetApplicationByIndex );
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListGetAppHandles", CUTest_APPMGR_ListGetAppHandles );
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_SetApplicationVisibility", CUTest_APPMGR_SetApplicationVisibility );
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_SetApplicationState", CUTest_APPMGR_SetApplicationState );
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_SetApplicationFocus", CUTest_APPMGR_SetApplicationFocus );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_GetFocusedApplication", CUTest_APPMGR_GetFocusedApplication );
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_GetApplicationState", CUTest_APPMGR_GetApplicationState );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Application_HasFocus", CUTest_APPMGR_Application_HasFocus );

    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListGetNumberOfLaunchRequestIds", CUTest_APPMGR_ListGetNumberOfLaunchRequestIds );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListAddRequestId", CUTest_APPMGR_ListAddRequestId );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListGetRequestId", CUTest_APPMGR_ListGetRequestId );

	test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListFindApplication", CUTest_APPMGR_ListFindApplication );
	test_handle  = CU_add_test( suite_handle, "Test_APPMGR_ListUpdateApplication", CUTest_APPMGR_ListUpdateApplication );
}

static void CUTest_AppListInit( void )
{
    STATUS status = ERROR;
    
    /* Test for AppList Init  - STATUS APPMGR_InitAppList( void ) */
    is_first = 0;
    status = APPMGR_InitAppList();
    CU_ASSERT_EQUAL(status, ERROR);

    is_first = 1;
    status = APPMGR_InitAppList();
    CU_ASSERT_EQUAL(status, ERROR);
    
    is_first = 2;
    status = APPMGR_InitAppList();
    CU_ASSERT_EQUAL(status, OK);
    
    is_first = 3;
    status = APPMGR_InitAppList();
    CU_ASSERT_EQUAL(status, ERROR);
    
    is_first = 4;
    status = APPMGR_InitAppList();
    CU_ASSERT_EQUAL(status, OK);
    
    
    is_first = 2;
}


static void CUTest_APPMGR_ListAddNumOfApplications( void )
{
    STATUS              status      = ERROR;
    ApplicationInfo     **appInfo    = NULL;
    uint32_t            count       = 0;
    uint32_t            i           = 0;
    
    /* Creating appInfo list to be added */
    appInfo = (ApplicationInfo ** ) malloc( 49 * sizeof( ApplicationInfo *) );
    for( i = 0; i < 49; i++ )
    {
        appInfo[i] = (ApplicationInfo * ) malloc( sizeof( ApplicationInfo ) );
		memset(appInfo[i],0,sizeof(ApplicationInfo));
        printf("\n UT : [%p]\n", appInfo[i]);
        appInfo[i]->appID        = i;
        appInfo[i]->focus        = FALSE;
        appInfo[i]->appState     = ApplicationStateUNDEF;
        appInfo[i]->visibility   = ApplicationVisibilityUNDEF;
		appInfo[i]->providerID   = 0xFFFF;
    }
    
    /* STATUS APPMGR_ListAddNumOfApplications( ApplicationInfo **appInfo, uint32_t count ) */
    
    printf( "\n\n ");

    /* Test - 1 */
    status = APPMGR_ListAddNumOfApplications( NULL, 3 );
    CU_ASSERT_EQUAL( status, ERROR );
    printf( "\n\n ");
    /* Test - 2 */
    status = APPMGR_ListAddNumOfApplications( appInfo, 0 );
    CU_ASSERT_EQUAL( status, ERROR );
    
#if 0
    /* Test - 3 */
    status = APPMGR_ListAddNumOfApplications( appInfo, 12 );
    CU_ASSERT_EQUAL( status, ERROR );
#endif
printf( "\n\n ");
    /* Test - 4 */
    is_first = 0;
    status = APPMGR_ListAddNumOfApplications( appInfo, 10 );
    CU_ASSERT_EQUAL( status, ERROR );
    
    /* Test - 5 */
    is_first = 1;
    status = APPMGR_ListAddNumOfApplications( appInfo, 10 );
    CU_ASSERT_EQUAL( status, ERROR );
    
     /* Test - 6 */
    is_first = 2;
    status = APPMGR_ListAddNumOfApplications( appInfo, 10 );
    CU_ASSERT_EQUAL( status, ERROR );

    
    /* Test - 7 */
    is_first = 3;
    status = APPMGR_ListAddNumOfApplications( appInfo, 49 );
    CU_ASSERT_EQUAL( status, OK );
    
    APPMGR_ListGetNumberOfApplications( &count );
    printf("\n APPMGR_ListGetNumberOfApplications returned count[%d] \n",count);
    /*count equals 48 incase of multi procees framework */
    #ifdef IGNORE_DEFAULT_APP
    CU_ASSERT_EQUAL( count, 48 );
    #else
    CU_ASSERT_EQUAL( count, 49 );
    #endif

    status = APPMGR_ListAddNumOfApplications( appInfo, 2 );
    CU_ASSERT_EQUAL( status, ERROR );

    printf( "\n\n ");
}

static void CUTest_APPMGR_ListAddApplication( void )
{
    STATUS              status      = ERROR;
    ApplicationInfo     *appInfo    = NULL;
	ULONG 				appHandle 	= 0U;
    
    appInfo = ( ApplicationInfo * )APIMalloc( 1 * sizeof( ApplicationInfo ) );
    if( appInfo )
    {
        appInfo->appID        = 49;
        appInfo->focus        = FALSE;
        appInfo->appState     = ApplicationStateUNDEF;        
        appInfo->visibility   = ApplicationVisibilityUNDEF;  
    }
    
    /* STATUS APPMGR_ListAddApplication( ApplicationInfo *appInfo ) */
    printf( "\n\n ");
    /* Test - 1 */
    status = APPMGR_ListAddApplication( NULL, &appHandle);
    CU_ASSERT_EQUAL( status, ERROR );
    printf( "\n\n ");
    
      /* Test - 2 */
    is_first = 0;
	appHandle = 0U;
    status = APPMGR_ListAddApplication( appInfo, &appHandle);
    CU_ASSERT_EQUAL( status, ERROR );
    
    /* Test - 3 */
    is_first = 1;
    status = APPMGR_ListAddApplication( appInfo, &appHandle);
    CU_ASSERT_EQUAL( status, ERROR );
    
    /* Test - 4 */
    is_first = 2;
    status = APPMGR_ListAddApplication( appInfo, &appHandle);
    CU_ASSERT_EQUAL( status, ERROR );
    
    /* Test - 5 */
    is_first = 3;
    status = APPMGR_ListAddApplication( appInfo, &appHandle);
	printf("CUTest_APPMGR_ListAddApplication status[%d], apphandle[%d]\n",status,appHandle);
    CU_ASSERT_EQUAL( status, OK );
	CU_ASSERT_EQUAL(appHandle,50);
    printf( "\n\n ");

    /* Test - 6 */
    status = APPMGR_ListAddApplication( appInfo, &appHandle);
    CU_ASSERT_EQUAL( status, ERROR );
    printf( "\n\n ");
}

static void CUTest_APPMGR_ListGetNumberOfApplications( void )
{
    STATUS status = ERROR;
    uint32_t count = 0;
    /* STATUS APPMGR_ListGetNumberOfApplications( uint32_t* count ) */
    printf( "\n\n ");
    /* Test - 1 */
    status = APPMGR_ListGetNumberOfApplications( NULL );
    CU_ASSERT_EQUAL( status, ERROR );
    printf( "\n\n ");
    /* Test -2 */
    
    is_first = 0;
    status = APPMGR_ListGetNumberOfApplications( &count );
    CU_ASSERT_EQUAL( status, ERROR );
    
    /* Test -3 */
    
    is_first = 1;
    status = APPMGR_ListGetNumberOfApplications( &count );
    CU_ASSERT_EQUAL( status, OK );
    
    printf("\n Number of applications [%d]\n", count);
    /* 49 incase of multi process framework*/
    #ifdef IGNORE_DEFAULT_APP
    CU_ASSERT_EQUAL( count, 49 );
    #else
    CU_ASSERT_EQUAL( count, 50 );
    #endif
    printf( "\n\n ");
}


static void CUTest_APPMGR_ListRemoveApplication( void )
{
    STATUS              status      = ERROR;
    ULONG               count       = 0;
    
    /* STATUS APPMGR_ListRemoveApplication( ULONG appHandle ) */
    
    printf( "\n\n ");
    /* Test - 1 */
    
    status = APPMGR_ListRemoveApplication( 12345 );
    CU_ASSERT_EQUAL( status, ERROR );
    
    printf( "\n\n ");
    /* Test - 2 */
    is_first = 114;
    nodeget_count = -1;
    status = APPMGR_ListRemoveApplication( 50 /*49*/ );
    CU_ASSERT_EQUAL( status, ERROR );
    
       
    nodeget_count = 51;
    APPMGR_ListGetNumberOfApplications( &count );
    printf("\n ====================================== ");
    printf("\n Number of applications [%d] -- status [%d]\n", count, status );
    printf(" ====================================== \n");
    
    
    /* Test - 3 */
    is_first = 1;
    status = APPMGR_ListRemoveApplication(  50 /*49*/ );
    CU_ASSERT_EQUAL( status, ERROR );
    printf("\n ====================================== ");
    printf("\n Number of applications [%d] -- status [%d]\n", count, status );
    printf(" ====================================== \n");
    
    
    /* Test - 4 */
    is_first = 4;
    status = APPMGR_ListRemoveApplication( 50 /*49*/ );
    CU_ASSERT_EQUAL( status, ERROR );
    
    printf("\n ====================================== ");
    printf("\n Number of applications [%d] -- status [%d]\n", count, status );
    printf(" ====================================== \n");
    
    is_first = 3;
    status = APPMGR_ListRemoveApplication( 50 /*49*/ );
    CU_ASSERT_EQUAL( status, OK );
    
    printf("\n ====================================== ");
    printf("\n Number of applications [%d] -- status [%d]\n", count, status );
    printf(" ====================================== \n");
    
    printf( "\n\n ");
}

static void CUTest_APPMGR_ListGetApplication( void )
{
    STATUS                          status          = ERROR;
    ApplicationInfo                 *appInfo        = NULL;
    uint32_t                        count           = 0;

    /* STATUS APPMGR_ListGetApplication( ULONG appHandle, ApplicationInfo *appInfo ) */
    
    printf( "\n CUTest_APPMGR_ListGetApplication Test 1\n ");
    /* Test - 1 */
    status = APPMGR_ListGetApplication( 12345, &appInfo );
    CU_ASSERT_EQUAL( status, ERROR );
    
    printf( "\n CUTest_APPMGR_ListGetApplication Test 2\n ");
    /* Test - 2 */
       
    status = APPMGR_ListGetApplication( 48, appInfo );
    CU_ASSERT_EQUAL( status, ERROR );
    
    printf( "\n CUTest_APPMGR_ListGetApplication Test 3\n ");
    is_first = 0;
    status = APPMGR_ListGetApplication( 48, appInfo );
    CU_ASSERT_EQUAL( status, ERROR );
    
    is_first = 114;
    nodeget_count = 0;
    printf( "\n CUTest_APPMGR_ListGetApplication Test 4\n ");
    status = APPMGR_ListGetApplication( 55, &appInfo );
    CU_ASSERT_EQUAL( status, ERROR );
    printf("\n ----> NodeGet Count is [%d]\n", nodeget_count );
    nodeget_count = 51;
    
    
    printf( "\n CUTest_APPMGR_ListGetApplication Test 5\n ");
    is_first = 1;
    status = APPMGR_ListGetApplication( /*48*/49, &appInfo );
    printf("\nUT APPMGR_ListGetApplication Test 5 returns with status[%d] \n",status);
    printf("\n UT APPMGR_ListGetApplication : [%d] \n", appInfo->appID );
    CU_ASSERT_EQUAL( status, OK );
    CU_ASSERT_EQUAL( appInfo->appID, 48 );
    
    printf( "\nCUTest_APPMGR_ListGetApplication Test end\n ");

}

static void CUTest_APPMGR_ListGetApplicationByIndex( void )
{
    STATUS              status      = ERROR;
    ApplicationInfo     *appInfo    = NULL;
    
    /* STATUS APPMGR_ListGetApplicationByIndex( ULONG appIndex, ApplicationInfo *appInfo ) */
    
    printf( "\nCUTest_APPMGR_ListGetApplicationByIndex Test 1\n ");
    /* Test - 1 */
    status = APPMGR_ListGetApplicationByIndex( 12345, &appInfo );
    CU_ASSERT_EQUAL( status, ERROR );
    CU_ASSERT_EQUAL( appInfo, NULL );
    
    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 2\n ");
    
    is_first = 0;
    status = APPMGR_ListGetApplicationByIndex( 0, &appInfo );
    CU_ASSERT_EQUAL( status, ERROR );

    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 3\n ");
    is_first = 1;
    status = APPMGR_ListGetApplicationByIndex( 0, &appInfo );
    CU_ASSERT_EQUAL( status, ERROR );
    
    is_first = 114;
    nodeget_count = 49;
    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 4\n ");
    status = APPMGR_ListGetApplicationByIndex( 2, &appInfo );
    CU_ASSERT_EQUAL( status, ERROR );
    printf("\n ----> NodeGet Count is [%d]\n", nodeget_count );
    nodeget_count = 51;
    is_first = 96;
    
    /* Test - 2 */
    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 5\n ");
    status = APPMGR_ListGetApplicationByIndex( 2, &appInfo );
    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 5 status[%d] appId[%d]\n ",status,appInfo->appID );
    CU_ASSERT_EQUAL( status, OK );
    CU_ASSERT_EQUAL( appInfo->appID, 2 );
    printf( "\n\n ");
    
     /* Test - 2 */
    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 6\n ");
    status = APPMGR_ListGetApplicationByIndex( 0, &appInfo );
    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 6 status[%d] appId[%d]\n ",status,appInfo->appID );
    CU_ASSERT_EQUAL( status, OK );
    CU_ASSERT_EQUAL( appInfo->appID, 0 );
    printf( "\n\n ");
    
     /* Test - 2 */
    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 7\n ");
    status = APPMGR_ListGetApplicationByIndex( 1, &appInfo );
    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 7 status[%d] appId[%d]\n ",status,appInfo->appID );
    CU_ASSERT_EQUAL( status, OK );
    CU_ASSERT_EQUAL( appInfo->appID, 1 );
    printf( "\n\n ");

    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 8\n ");
    status = APPMGR_ListGetApplicationByIndex( 48, &appInfo );
    printf( "\n CUTest_APPMGR_ListGetApplicationByIndex test 8 status[%d] appId[%d]\n ",status,appInfo->appID );
    CU_ASSERT_EQUAL( status, OK );
    CU_ASSERT_EQUAL( appInfo->appID, 48 );
    printf( "\n\n ");
}


static void CUTest_APPMGR_ListGetAppHandles( void )
{
    STATUS              status      = ERROR;
    ULONG               count       = 0;
    ULONG               **appHandles = NULL;
    
    /* STATUS APPMGR_ListGetAppHandles( ULONG *count, ULONG **appHandles ) */
    
    appHandles = (ULONG **)APIMalloc(sizeof( ULONG *));
    /* Test - 1 */
    status = APPMGR_ListGetAppHandles( NULL, NULL );
    CU_ASSERT_EQUAL( status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
    
    /* Test - 2 */
    status = APPMGR_ListGetAppHandles( &count, NULL );
    CU_ASSERT_EQUAL( status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
    
    /* Test - 3 */
    status = APPMGR_ListGetAppHandles( NULL, appHandles );
    CU_ASSERT_EQUAL( status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
    
    /* Test - 4 */
    
    is_first = 0;
    status = APPMGR_ListGetAppHandles( &count, appHandles );
    CU_ASSERT_EQUAL( status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
    
    is_first = 118;
    status = APPMGR_ListGetAppHandles( &count, appHandles );
    CU_ASSERT_EQUAL( status, ERROR); 
    
    is_first = 1;
    status = APPMGR_ListGetAppHandles( &count, appHandles );
    CU_ASSERT_EQUAL( status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
    
    is_first = 114;
    nodeget_count = 49;
    status = APPMGR_ListGetAppHandles( &count, appHandles );
    CU_ASSERT_EQUAL( status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR );
    
    nodeget_count = 48;
    status = APPMGR_ListGetAppHandles( &count, appHandles );
    CU_ASSERT_EQUAL( status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR );
    
    printf("\n -------> NodeGet Count is [%d]\n", nodeget_count );
    nodeget_count = 51;
    
    is_first = 6;
    status = APPMGR_ListGetAppHandles( &count, appHandles );
    CU_ASSERT_EQUAL( status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR );
    
    is_first = 98;
    status = APPMGR_ListGetAppHandles( &count, appHandles );
    printf("\n CUTest_APPMGR_ListGetAppHandles count[%d] appHandles[%d] \n",count,(*appHandles)[4]);

#ifdef IGNORE_DEFAULT_APP
    CU_ASSERT_EQUAL( count, 48 );
    CU_ASSERT_EQUAL( (*appHandles)[4], /*5*/ 5 );
#else
    CU_ASSERT_EQUAL( count, 49 );
    CU_ASSERT_EQUAL( (*appHandles)[4], 5 );
#endif
}


static void CUTest_APPMGR_SetApplicationVisibility( void )
{
    STATUS              status      = ERROR;
    
    /* STATUS APPMGR_SetApplicationVisibility( ULONG appHandle, ApplicationVisibility visibility ) */
    
    /* Test - 1 */
    status = APPMGR_SetApplicationVisibility( 5 , ApplicationVisibilityUNDEF );
    CU_ASSERT_EQUAL( status, ERROR_APP_ALREADY_IN_SAME_STATE );
    
    /* Test - 2 */
    status = APPMGR_SetApplicationVisibility( 9876 , ApplicationVisibilityShown );
    CU_ASSERT_EQUAL( status, ERROR );
    
    /* Test - 3 */
    status = APPMGR_SetApplicationVisibility( 5 , ApplicationVisibilityShown );
    CU_ASSERT_EQUAL( status, OK );
    
}

static void CUTest_APPMGR_SetApplicationState( void )
{
    STATUS              status      = ERROR;
    
    /* STATUS APPMGR_SetApplicationState( ULONG appHandle, ApplicationState state ) */
    
    /* Test - 1 */
    status = APPMGR_SetApplicationState( 5 , ApplicationStateUNDEF );
    CU_ASSERT_EQUAL( status, ERROR_APP_ALREADY_IN_SAME_STATE );
    
    /* Test - 2 */
    status = APPMGR_SetApplicationState( 9876 , ApplicationStateRunning );
    CU_ASSERT_EQUAL( status, ERROR );
    
    /* Test - 3 */
    status = APPMGR_SetApplicationState( 5 , ApplicationStateRunning );
    CU_ASSERT_EQUAL( status, OK );
}

static void CUTest_APPMGR_SetApplicationFocus( void )
{
    STATUS              status      = ERROR;
    
    /* STATUS APPMGR_SetApplicationFocus( ULONG appHandle, BOOLEAN focus ) */
    
    /* Test - 1 */
    status = APPMGR_SetApplicationFocus( 12345, TRUE );
    CU_ASSERT_EQUAL( status, ERROR );
    
    /* Test - 2 */
    status = APPMGR_SetApplicationFocus( 25/*24*/, TRUE );
    CU_ASSERT_EQUAL( status, OK );
}

static void CUTest_APPMGR_GetFocusedApplication( void )
{
    STATUS              status      = ERROR;
    ULONG               appHandles  = 0;
    
    /* STATUS APPMGR_GetFocusedApplication( ULONG *appHandle ) */
    
    /* Test - 1 */
    status = APPMGR_GetFocusedApplication( NULL );
    CU_ASSERT_EQUAL( status, ERROR );
    
    is_first = 0;
    status = APPMGR_GetFocusedApplication( &appHandles );
    printf("\nCUTest_APPMGR_GetFocusedApplication test 2 with status [%d] appHandles[%x]\n ",status,appHandles);
    CU_ASSERT_EQUAL( status, OK );
    
    
    is_first = 1;
    status = APPMGR_GetFocusedApplication( &appHandles );
    CU_ASSERT_EQUAL( status, OK );
    
    status = APPMGR_SetApplicationFocus( 25/*24*/, FALSE );
    status = APPMGR_GetFocusedApplication( &appHandles );
    CU_ASSERT_EQUAL( status, ERROR );
    
    
    is_first = 255;
    status = APPMGR_SetApplicationFocus( 25/*24*/, TRUE );
    
    /* Test - 2 */
    status = APPMGR_GetFocusedApplication( &appHandles );
    CU_ASSERT_EQUAL( status, OK );
    CU_ASSERT_EQUAL( appHandles, 25/*24*/ );
    
}

static void CUTest_APPMGR_GetApplicationState( void )
{
    STATUS              status      = ERROR;
    ApplicationState    state       = 0;
    
    /* STATUS APPMGR_ListGetApplicationState( ULONG appHandle, ApplicationState *state ) */
    
    /* Test - 1 */
    status = APPMGR_GetApplicationState( 26, NULL );
    CU_ASSERT_EQUAL( status, ERROR );
    
    /* Test - 2 */
    status = APPMGR_GetApplicationState( 1234, &state );
    CU_ASSERT_EQUAL( status, ERROR );
    
    /* Test - 3 */
    status = APPMGR_GetApplicationState( 5, &state );
	printf("CUTest_APPMGR_GetApplicationState status[%d], state[%d]\n",status,state);
    CU_ASSERT_EQUAL( status, OK );
    CU_ASSERT_EQUAL( state, ApplicationStateRunning );
    
}

static void CUTest_APPMGR_Application_HasFocus( void )
{
    BOOLEAN             focus       = FALSE;
    
    /* BOOLEAN APPMGR_Application_HasFocus( ULONG appHandle ) */
    
    /* Test - 1 */
    focus = APPMGR_Application_HasFocus( 12345 );
    CU_ASSERT_EQUAL( focus, FALSE );
    
    /* Test - 2 */
    focus = APPMGR_Application_HasFocus( 25/*24*/ );
    CU_ASSERT_EQUAL( focus, TRUE );
}
static void CUTest_APPMGR_ListGetNumberOfLaunchRequestIds ( void )
{
    STATUS              status      = ERROR;
    uint32_t            count       = 0;
    
    
    status = APPMGR_ListGetNumberOfLaunchRequestIds( NULL );
    CU_ASSERT_EQUAL( status, ERROR );

    is_first = 0;
    status = APPMGR_ListGetNumberOfLaunchRequestIds( &count );
    CU_ASSERT_EQUAL( status, ERROR );
    
    is_first = 1;
    status = APPMGR_ListGetNumberOfLaunchRequestIds( &count );
    CU_ASSERT_EQUAL( status, OK );
}

static void CUTest_APPMGR_ListAddRequestId( void )
{
    STATUS status = ERROR;
    int i = 0;
    
    is_first = 0;
    status = APPMGR_ListAddRequestId( 0 );
    CU_ASSERT_EQUAL( status, ERROR );
    
    is_first = 1;
    status = APPMGR_ListAddRequestId( 0 );
    CU_ASSERT_EQUAL( status, ERROR );
    
    is_first = 2;
    status = APPMGR_ListAddRequestId( 0 );
    CU_ASSERT_EQUAL( status, ERROR );
    
    is_first = 3;
    status = APPMGR_ListAddRequestId( 0 );
    CU_ASSERT_EQUAL( status, OK );
    
    for( i = 0; i < 49 ; i++ )
    {
        status = APPMGR_ListAddRequestId( i+ 1 );
        CU_ASSERT_EQUAL( status, OK );
    }
    
    status = APPMGR_ListAddRequestId( 53 );
    CU_ASSERT_EQUAL( status, ERROR );
}

static void CUTest_APPMGR_ListGetRequestId( void )
{
    STATUS status = ERROR;
    ULONG requestId;
    
    status = APPMGR_ListGetRequestId( NULL );
    CU_ASSERT_EQUAL( status, ERROR );
    
    status = APPMGR_ListGetRequestId( &requestId );
    CU_ASSERT_EQUAL( status, OK );
    
    is_first = 1;
    status = APPMGR_ListGetRequestId( &requestId );
    CU_ASSERT_EQUAL( status, ERROR );
    
    requestId = 0;
    is_first = 2;
    status = APPMGR_ListGetRequestId( &requestId );
    CU_ASSERT_EQUAL( status, OK );
}

static void CUTest_APPMGR_ListFindApplication(void)
{
	STATUS status = ERROR;
	ApplicationInfo appInfo, *listAppInfo = NULL;
	ULONG appHandle = 0;
    is_first = 0;
    nodeget_count = 0;
	memset(&appInfo,0,sizeof(ApplicationInfo));

	status = APPMGR_ListFindApplication(NULL,&appHandle,&listAppInfo);
	CU_ASSERT_EQUAL(status,ERROR);
	status = APPMGR_ListFindApplication(&appInfo,NULL,&listAppInfo);
	CU_ASSERT_EQUAL(status,ERROR);
	status = APPMGR_ListFindApplication(&appInfo,&appHandle,NULL);
	CU_ASSERT_EQUAL(status,ERROR);


	appInfo.providerID = 0xf;
	appInfo.appID = 500;
	status = APPMGR_ListFindApplication(&appInfo,&appHandle,&listAppInfo);
	CU_ASSERT_EQUAL(status,ERROR);

	appInfo.providerID = 0xffff;
	appInfo.appID = 5;
    is_first = 0;
    nodeget_count = 0;

	status = APPMGR_ListFindApplication(&appInfo,&appHandle,&listAppInfo);
	CU_ASSERT_EQUAL(status,OK);
	CU_ASSERT_PTR_NOT_NULL(listAppInfo);
	if(listAppInfo)
	{
		CU_ASSERT_EQUAL(listAppInfo->providerID, appInfo.providerID);
		CU_ASSERT_EQUAL(listAppInfo->appID, appInfo.appID);
	}
	CU_ASSERT_EQUAL(appHandle, 6);
	
}

static void CUTest_APPMGR_ListUpdateApplication(void)
{
	STATUS status = ERROR;
	ApplicationInfo appInfo, *listAppInfo = NULL;
	ULONG appHandle = 0;
    is_first = 0;
    nodeget_count = 0;
	memset(&appInfo,0,sizeof(ApplicationInfo));

	status = APPMGR_ListUpdateApplication( NULL, 6);
	CU_ASSERT_EQUAL(status,ERROR);

	status = APPMGR_ListUpdateApplication( &appInfo, APPMGR_OBJECT_ILLEGAL_HANDLE);
	CU_ASSERT_EQUAL(status,ERROR);

	appInfo.providerID = 0xf;
	appInfo.appID = 500;

	status = APPMGR_ListUpdateApplication( &appInfo, 700);
	CU_ASSERT_EQUAL(status,ERROR);

    is_first = 0;
    nodeget_count = 0;
	appInfo.providerID = 0xffff;
	appInfo.appID = 5;
	appInfo.version="20";

	status = APPMGR_ListUpdateApplication( &appInfo, 6);
	CU_ASSERT_EQUAL(status,OK);
	
}

/* End of file */

