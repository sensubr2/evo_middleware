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
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#include "CUnit.h"
#include "Automated.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "appmgrevent.h"

/* For prototype of debugmessage() */
#include "applog.h"

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_dlist.h"
#include "appinfo.h"
#include "applist.h"

/* STUB ERROR */
#define APPLIFECYCLE_STUBS_GENERATE_ERROR_1    0
#define APPLIFECYCLE_STUBS_GENERATE_ERROR_2    1
#define APPLIFECYCLE_STUBS_GENERATE_NO_ERROR   2

void CUNIT_Test_AppLifeCycle( void );

extern uint8_t generate_error = APPLIFECYCLE_STUBS_GENERATE_NO_ERROR;

uint8_t isExternal = TRUE;


static void Cunit_AppLifeCycle_TestSuite( void );

static int CUnit_applifecycle_init_suite( void );
static int CUnit_applifecycle_clean_suite( void );

static void CUTest_APPMGR_Server_AppHideView( void );
static void CUTest_APPMGR_Server_AppShowView( void );
static void CUTest_APPMGR_Internal_KillEngine( void );
static void CUTest_APPMGR_Client_AppHideView( void );

static void Test_APPMGR_Server_AppLaunch( void );
static void Test_APPMGR_Server_AppDestroy( void );
static void Test_APPMGR_Client_AppLaunch( void );
static void Test_APPMGR_Client_AppDestroy( void );
static void Test_APPMGRApplicationLaunchHandler( void );


#ifdef FEATURE_VWS_SUPPORT
static void Test_APPMGR_Internal_getCachedAppInfo( void );
#else
static void Test_APPMGR_Internal_SendCMAFRequestStatus( void );
#endif


static int CUnit_applifecycle_init_suite( void )
{
    STATUS status = ERROR;
    ApplicationInfo     *appInfo      = NULL;    
    ULONG appHandle = 0;
    
    APPMGR_InitAppList( );

/* appinfos for cmaf hideview, showview apis*/
	appInfo = ( ApplicationInfo * )APIMalloc( 1 * sizeof( ApplicationInfo ) );
    if( appInfo )
    {
        appInfo->appID        = 1;
        appInfo->focus        = FALSE;
        appInfo->appState     = ApplicationStateLoading;
        appInfo->downLoadState= DOWNLOAD_FINISHED;
        appInfo->visibility   = ApplicationVisibilityShown; 
	 appInfo->signallingData.transportData.startObject   = "http://10.100.88.43/index3.html";
	 appInfo->type         = APPTYPE_HTML;
	 appHandle=0;
	 APPMGR_ListAddApplication(appInfo,&appHandle);		
    }
        appInfo = (ApplicationInfo * ) APIMalloc( sizeof( ApplicationInfo ) );
    if( appInfo )
    {
        appInfo->appID        = 2;
        appInfo->focus        = FALSE;
        appInfo->appState     = ApplicationStateUNDEF;
        appInfo->downLoadState= DOWNLOAD_STARTED;        
        appInfo->visibility   = ApplicationVisibilityUNDEF;   
        appInfo->signallingData.transportData.startObject   = "http://10.100.88.43/index_0.html";
        appInfo->type         = APPTYPE_HTML;
	APPMGR_ListAddApplication(appInfo,&appHandle);		
    }
        appInfo = (ApplicationInfo * ) APIMalloc( sizeof( ApplicationInfo ) );
    if( appInfo )
    {
        appInfo->appID        = 3;
        appInfo->focus        = FALSE;
        appInfo->appState     = ApplicationStateUNDEF;
        appInfo->downLoadState= DOWNLOAD_FINISHED;
        appInfo->visibility   = ApplicationVisibilityUNDEF;   
        appInfo->signallingData.transportData.startObject   = "http://10.100.88.43/index_0.html";
        appInfo->type         = APPTYPE_HTML;
	APPMGR_ListAddApplication(appInfo,&appHandle);		
    }    

/* appinfos for cmaf launch, destroy api's*/
    
    appInfo = ( ApplicationInfo * )APIMalloc( 1 * sizeof( ApplicationInfo ) );
    if( appInfo )
    {
        appInfo->appID        = 4;
        appInfo->focus        = FALSE;
        appInfo->appState     = ApplicationStateStopped;
        appInfo->downLoadState= DOWNLOAD_FINISHED;
        appInfo->visibility   = ApplicationVisibilityHidden; 
		appInfo->signallingData.transportData.startObject   = "http://10.100.88.43/index_13.html";
		appInfo->type         = APPTYPE_HTML;
		appHandle=0;
		APPMGR_ListAddApplication(appInfo,&appHandle);		
    }	
    appInfo = ( ApplicationInfo * )APIMalloc( 1 * sizeof( ApplicationInfo ) );
    if( appInfo )
    {
        appInfo->appID        = 5;
        appInfo->focus        = FALSE;
        appInfo->appState     = ApplicationStateStopped;
        appInfo->downLoadState= DOWNLOAD_FINISHED;
        appInfo->visibility   = ApplicationVisibilityUNDEF; 
		appInfo->signallingData.transportData.startObject   = "http://10.100.88.43/index.html";
		appInfo->type         = APPTYPE_HTML;
		appHandle=0;
		APPMGR_ListAddApplication(appInfo,&appHandle);		
    }
	appInfo = ( ApplicationInfo * )APIMalloc( 1 * sizeof( ApplicationInfo ) );
    if( appInfo )
    {
        appInfo->appID        = 6;
        appInfo->focus        = FALSE;
        appInfo->appState     = ApplicationStateStopped;
        appInfo->downLoadState= DOWNLOAD_FINISHED;
        appInfo->visibility   = ApplicationVisibilityShown; 
		appInfo->signallingData.transportData.startObject   = "http://10.100.88.43/index2.html";
		appInfo->type         = APPTYPE_HTML;
		appHandle=0;
		APPMGR_ListAddApplication(appInfo,&appHandle);		
    }
	
	appInfo = ( ApplicationInfo * )APIMalloc( 1 * sizeof( ApplicationInfo ) );
    if( appInfo )
    {
        appInfo->appID        = 7;
        appInfo->focus        = FALSE;
        appInfo->appState     = ApplicationStateStopped;
        appInfo->downLoadState= DOWNLOAD_FINISHED;
        appInfo->visibility   = ApplicationVisibilityUNDEF; 
		appInfo->signallingData.transportData.startObject   = "http://10.100.88.43/sampleapp.fdr";
		appInfo->type         = APPTYPE_JAVA;
		appHandle=0;
		APPMGR_ListAddApplication(appInfo,&appHandle);		
    }		
	appInfo = ( ApplicationInfo * )APIMalloc( 1 * sizeof( ApplicationInfo ) );
    if( appInfo )
    {
        appInfo->appID        = 8;
        appInfo->focus        = FALSE;
        appInfo->appState     = ApplicationStateStopped;
        appInfo->downLoadState= DOWNLOAD_FINISHED;
        appInfo->visibility   = ApplicationVisibilityUNDEF; 
		appInfo->signallingData.transportData.startObject   = "http://10.100.88.43/sampleapp2.fdr";
		appInfo->type         = APPTYPE_JAVA;
		appHandle=0;
		APPMGR_ListAddApplication(appInfo,&appHandle);		
    }
    
    return ( 0 );
}

static int CUnit_applifecycle_clean_suite( void )
{
    printf("\n ^&^&^^^^^^^^^^^^^^^^^^^^^^^^^^&&&&&&&&&&&& \n");
    return ( 0 );
}


void CUNIT_Test_AppLifeCycle( void )
{
    /*for console mode*/
	CU_initialize_registry();
    Cunit_AppLifeCycle_TestSuite();
	CU_set_output_filename("applifecycle");
	CU_automated_run_tests();
	CU_list_tests_to_file();
}

static void Cunit_AppLifeCycle_TestSuite( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "AppLifeCycle-UT", CUnit_applifecycle_init_suite, CUnit_applifecycle_clean_suite );

    test_handle  = CU_add_test( suite_handle, "CUTest_APPMGR_Server_AppHideView", CUTest_APPMGR_Server_AppHideView );
    test_handle  = CU_add_test( suite_handle, "CUTest_APPMGR_Server_AppShowView", CUTest_APPMGR_Server_AppShowView );
    test_handle  = CU_add_test( suite_handle, "CUTest_APPMGR_Internal_KillEngine", CUTest_APPMGR_Internal_KillEngine );
    test_handle  = CU_add_test( suite_handle, "CUTest_APPMGR_Client_AppHideView", CUTest_APPMGR_Client_AppHideView );
    
    
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Server_AppLaunch", Test_APPMGR_Server_AppLaunch );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Server_AppDestroy", Test_APPMGR_Server_AppDestroy );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGRApplicationLaunchHandler", Test_APPMGRApplicationLaunchHandler );	
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Client_AppLaunch", Test_APPMGR_Client_AppLaunch );		
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Client_AppDestroy", Test_APPMGR_Client_AppDestroy );

#ifdef FEATURE_VWS_SUPPORT
	test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Internal_getCachedAppInfo", Test_APPMGR_Internal_getCachedAppInfo );
#else
	test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Internal_SendCMAFRequestStatus", Test_APPMGR_Internal_SendCMAFRequestStatus );
#endif
}

static void Test_APPMGR_Server_AppLaunch( void )
{
    STATUS status = ERROR;
	ULONG appHandle;
	ULONG requestId = 1;

	generate_error = 118;

    /* Test for invalid APPMGR_Server_AppLaunch */
    printf("\n Test_APPMGR_Server_AppLaunch -- >TEST 1 \n");
    appHandle = 1234;
    status = APPMGR_Server_AppLaunch(requestId++, appHandle);
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);	

	/* Test for invalid APPMGR_Server_AppLaunch */
	printf("\n Test_APPMGR_Server_AppLaunch -- >TEST 2 \n");
    appHandle = 4;
    status = APPMGR_Server_AppLaunch(requestId++, appHandle);
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

    generate_error =3;
   	printf("\n Test_APPMGR_Server_AppLaunch -- >TEST 3 \n");
    appHandle = 5;
    APPMGR_SetApplicationFocus(4, TRUE);
	APPMGR_SetApplicationState(4, ApplicationStateRunning);
	APPMGR_SetApplicationVisibility( 4, ApplicationVisibilityShown);
	
    status = APPMGR_Server_AppLaunch(requestId++, appHandle);
    CU_ASSERT_EQUAL(status, ERROR);

    generate_error = 118;    
   	printf("\n Test_APPMGR_Server_AppLaunch -- >TEST 4 \n");
    appHandle = 5;
    APPMGR_SetApplicationFocus(4, TRUE);
	APPMGR_SetApplicationState(4, ApplicationStateStopped);
	APPMGR_SetApplicationVisibility( 4, ApplicationVisibilityShown);
	
    status = APPMGR_Server_AppLaunch(requestId++, appHandle);
    CU_ASSERT_EQUAL(status, ERROR);

    printf("\n Test_APPMGR_Server_AppLaunch -- >TEST 5 \n");
    appHandle = 5;
    APPMGR_SetApplicationFocus(4, TRUE);
	APPMGR_SetApplicationState(4, ApplicationStateRunning);
	APPMGR_SetApplicationVisibility(4, ApplicationVisibilityShown);

	APPMGR_SetApplicationState(5, ApplicationStateStopping);
	
    status = APPMGR_Server_AppLaunch(requestId++, appHandle);
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALID_APPSTATE);

    generate_error = 7;
    
	printf("\n Test_APPMGR_Server_AppLaunch -- >TEST 6 \n");
    appHandle = 5;
    APPMGR_SetApplicationFocus(4, TRUE);
	APPMGR_SetApplicationState(4, ApplicationStateRunning);
	APPMGR_SetApplicationVisibility( 4, ApplicationVisibilityShown);
	APPMGR_SetApplicationState(5, ApplicationStateStopped);
	
    status = APPMGR_Server_AppLaunch(requestId++, appHandle);
    CU_ASSERT_EQUAL(status, OK);
 
    APPMGR_SetApplicationFocus(5, FALSE);
	APPMGR_SetApplicationState(5, ApplicationStateStopped);
	APPMGR_SetApplicationVisibility( 5, ApplicationVisibilityHidden);
    
    generate_error = 118;

    
	/* Test for valid APPMGR_Server_AppLaunch */
	printf("\n Test_APPMGR_Server_AppLaunch -- >TEST 7 \n");
    appHandle = 5;
    APPMGR_SetApplicationFocus(4, TRUE);
	APPMGR_SetApplicationState(4, ApplicationStateRunning);
	APPMGR_SetApplicationVisibility(4, ApplicationVisibilityShown);
	APPMGR_SetApplicationState(5, ApplicationStateStopped);
	
    status = APPMGR_Server_AppLaunch(requestId++, appHandle);
    CU_ASSERT_EQUAL(status, OK);

    APPMGR_SetApplicationFocus(5, FALSE);
	APPMGR_SetApplicationState(5, ApplicationStateStopped);
	APPMGR_SetApplicationVisibility( 5, ApplicationVisibilityHidden);
    

	/* Test for valid APPMGR_Server_AppLaunch */
	printf("\n Test_APPMGR_Server_AppLaunch -- >TEST 8 \n");
    appHandle = 5;

	APPMGR_SetApplicationFocus(6, TRUE);
	APPMGR_SetApplicationState(6, ApplicationStateRunning);
    APPMGR_SetApplicationVisibility(6, ApplicationVisibilityShown);
    
	APPMGR_SetApplicationState(5, ApplicationStateRunning);
	APPMGR_SetApplicationFocus(5, FALSE);
	APPMGR_SetApplicationVisibility(5, ApplicationVisibilityHidden);


    status = APPMGR_Server_AppLaunch(requestId++, appHandle);
    //CU_ASSERT_EQUAL(status, OK); [priv_MultiWebViewModeAppLaunch] success for only multi webview mode
	/* In case of Exclusive mode [priv_ExclusiveModeAppLaunch] this test case is expected to fail */
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALID_APPSTATE);
    
    APPMGR_SetApplicationFocus(5, FALSE);
	APPMGR_SetApplicationState(5, ApplicationStateStopped);
	APPMGR_SetApplicationVisibility( 5, ApplicationVisibilityHidden);

    printf("\n Test_APPMGR_Server_AppLaunch -- >TEST Exiting \n");
}


static void Test_APPMGR_Server_AppDestroy( void )
{
    STATUS status = ERROR;
	ULONG appHandle;
	ULONG requestId = 1;
    
    /* Test for valid APPMGR_Server_AppDestroy */
    appHandle = 4;

    APPMGR_SetApplicationFocus(5, TRUE);
	APPMGR_SetApplicationState(5, ApplicationStateRunning);
	APPMGR_SetApplicationVisibility(5, ApplicationVisibilityHidden);
    
    APPMGR_SetApplicationFocus(4, FALSE);
	APPMGR_SetApplicationState(4, ApplicationStateRunning);
	APPMGR_SetApplicationVisibility(4, ApplicationVisibilityShown);
    status = APPMGR_Server_AppDestroy(requestId++, appHandle,FALSE);
    CU_ASSERT_EQUAL(status, OK);

    appHandle = 0x1234;
    status = APPMGR_Server_AppDestroy(requestId++, appHandle,FALSE);
    CU_ASSERT_EQUAL(status, ERROR);

    appHandle = 1;
    status = APPMGR_Server_AppDestroy(requestId++, appHandle,FALSE);
    CU_ASSERT_EQUAL(status, OK);

    appHandle = 5;

    APPMGR_SetApplicationFocus(4, FALSE);
    APPMGR_SetApplicationState(4, ApplicationStateStopped);
  	APPMGR_SetApplicationVisibility( 4, ApplicationVisibilityHidden);
  	
	APPMGR_SetApplicationState(1, ApplicationStateRunning);
	APPMGR_SetApplicationFocus(1, FALSE);
	APPMGR_SetApplicationVisibility( 1, ApplicationVisibilityHidden);

    
    APPMGR_SetApplicationFocus(5, TRUE);
	APPMGR_SetApplicationState(5, ApplicationStateRunning);
	APPMGR_SetApplicationVisibility(5, ApplicationVisibilityShown);
    status = APPMGR_Server_AppDestroy(requestId++, appHandle,FALSE);
    CU_ASSERT_EQUAL(status, OK);


    /* Test for invalid APPMGR_Server_AppDestroy */
    appHandle = 8;
    status = APPMGR_Server_AppDestroy(requestId++, appHandle,FALSE);
    CU_ASSERT_EQUAL(status, ERROR);

}

static void Test_APPMGRApplicationLaunchHandler( void )
{
    STATUS status = ERROR;
    APPMGR_APP_LAUNCH_PARAM param;
    printf("\n Test_APPMGRApplicationLaunchHandler -- >TEST 1 \n");
    status = APPMGRApplicationLaunchHandler( 0 , NULL );
    CU_ASSERT_EQUAL(status, ERROR);
    
    param.requestId = 0;
    param.appHandle = 1;
    
    APPMGR_SetApplicationFocus(4, TRUE);
	APPMGR_SetApplicationState(4, ApplicationStateRunning);
	APPMGR_SetApplicationVisibility( 4, ApplicationVisibilityShown);

    printf("\n Test_APPMGRApplicationLaunchHandler -- >TEST 2 \n");
    status = APPMGRApplicationLaunchHandler( 0 , &param );
    printf("\n Test_APPMGRApplicationLaunchHandler status[%d] \n",status);
    //CU_ASSERT_EQUAL(status, OK); [priv_MultiWebViewModeAppLaunch] success for only multi webview mode
	/* In case of Exclusive mode [priv_ExclusiveModeAppLaunch] this test case is expected to fail */
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALID_APPSTATE);
    
}


static void Test_APPMGR_Client_AppLaunch( void )
{
    STATUS status = ERROR;
	ULONG appHandle;
	ULONG requestId = 1;
	
    /* Test for valid APPMGR_Client_LaunchApplication */
    appHandle = 4;
    status = APPMGR_Client_AppLaunch(requestId++, appHandle);
    CU_ASSERT_EQUAL(status, OK);
	
	
}

static void Test_APPMGR_Client_AppDestroy( void )
{
    STATUS status = ERROR;
	ULONG appHandle;
	ULONG requestId = 1;
    /* Test for valid APPMGR_Client_AppDestroy */
    appHandle = 4;
    status = APPMGR_Client_AppDestroy(requestId++, appHandle);
    CU_ASSERT_EQUAL(status, OK);

}

static void CUTest_APPMGR_Client_AppHideView( void )
{
    STATUS status = ERROR;
    
    generate_error = APPLIFECYCLE_STUBS_GENERATE_ERROR_1;
    status = APPMGR_Client_AppHideView( 0 );
    CU_ASSERT_EQUAL( status, APPMGR_CLIENT_STATUS_IPC_ERROR );
    
    generate_error = APPLIFECYCLE_STUBS_GENERATE_NO_ERROR;
    status = APPMGR_Client_AppHideView( 0 );
    CU_ASSERT_EQUAL( status, OK );
    
}



static void CUTest_APPMGR_Server_AppHideView( void )
{
    STATUS status = ERROR;

    generate_error = APPLIFECYCLE_STUBS_GENERATE_NO_ERROR;
    /* Test 1 */
    printf("\n APPMGR_Server_AppHideView -- >TEST 1 \n");
    status = APPMGR_Server_AppHideView( 1234, FALSE );
    CU_ASSERT_EQUAL( status, ERROR );

    /* Test 2 */
    printf("\n APPMGR_Server_AppHideView -- >TEST 2 \n");
    status = APPMGR_Server_AppHideView( 2, FALSE );
    CU_ASSERT_EQUAL( status, ERROR );

    /* Test 3 */
    printf("\n APPMGR_Server_AppHideView -- >TEST 3 \n");
    APPMGR_SetApplicationFocus( 2, TRUE );
    status = APPMGR_Server_AppHideView( 2, FALSE );
    CU_ASSERT_EQUAL( status, ERROR );

    
    APPMGR_SetApplicationState( 2, ApplicationStateRunning );
    
    generate_error = APPLIFECYCLE_STUBS_GENERATE_ERROR_1;
    /* Test 4 */
    printf("\n APPMGR_Server_AppHideView -- >TEST 4 \n");
    status = APPMGR_Server_AppHideView( 2, FALSE );
    CU_ASSERT_EQUAL( status, ERROR );

    /* Test 5 */
    printf("\n APPMGR_Server_AppHideView -- >TEST 5 \n");
    generate_error = APPLIFECYCLE_STUBS_GENERATE_ERROR_2;
    status = APPMGR_Server_AppHideView( 2, FALSE );
    CU_ASSERT_EQUAL( status, OK );

    /* Test 6 */
    generate_error = APPLIFECYCLE_STUBS_GENERATE_NO_ERROR;
    printf("\n APPMGR_Server_AppHideView -- >TEST 6 \n");
    APPMGR_SetApplicationFocus( 3, TRUE );
    APPMGR_SetApplicationVisibility( 3, ApplicationVisibilityShown );
    status = APPMGR_Server_AppHideView( 2, FALSE );
    CU_ASSERT_EQUAL( status, OK );

    
    /* Test 7 */
    APPMGR_SetApplicationFocus( 3, TRUE );
    APPMGR_SetApplicationState( 3, ApplicationStateRunning );
    printf("\n APPMGR_Server_AppHideView -- >TEST 7 \n");
    status = APPMGR_Server_AppHideView( 2, TRUE );
    CU_ASSERT_EQUAL( status, ERROR );



    /* Test 8 */
    generate_error = APPLIFECYCLE_STUBS_GENERATE_ERROR_1;
    status = APPMGR_Server_AppHideView(1 /*0x31*/, TRUE );
    CU_ASSERT_EQUAL( status, ERROR );

    
    return;
}


static void CUTest_APPMGR_Server_AppShowView( void )
{
    STATUS status = ERROR;
    
    generate_error = APPLIFECYCLE_STUBS_GENERATE_NO_ERROR;
    /* Test 1 */
    printf("\n APPMGR_Server_AppShowView -- >TEST 1 \n");
    status = APPMGR_Server_AppShowView( 1234, FALSE );
    CU_ASSERT_EQUAL( status, ERROR );

    /* Test 2 */
    printf("\n APPMGR_Server_AppShowView -- >TEST 2 \n");
    APPMGR_SetApplicationFocus( 2, TRUE );
    status = APPMGR_Server_AppShowView( 2, FALSE );
    CU_ASSERT_EQUAL( status, ERROR );

    /* Test 3 */
    printf("\n APPMGR_Server_AppShowView -- >TEST 3 \n");
    APPMGR_SetApplicationState( 2, ApplicationStateStopped );
    APPMGR_SetApplicationFocus( 2, FALSE );
    status = APPMGR_Server_AppShowView( 2, FALSE );
    CU_ASSERT_EQUAL( status, ERROR );    

    /* Test 4 */
    printf("\n APPMGR_Server_AppShowView -- >TEST 4 \n");
    generate_error = APPLIFECYCLE_STUBS_GENERATE_ERROR_1;
    APPMGR_SetApplicationState( 2, ApplicationStateRunning );
    status = APPMGR_Server_AppShowView( 2 , FALSE);
    CU_ASSERT_EQUAL( status, ERROR );    
    
    printf("\n APPMGR_Server_AppShowView -- >TEST 5 \n");
    generate_error = APPLIFECYCLE_STUBS_GENERATE_ERROR_2;
    status = APPMGR_Server_AppShowView( 2 , FALSE);
    CU_ASSERT_EQUAL( status, ERROR );
    
    generate_error = APPLIFECYCLE_STUBS_GENERATE_NO_ERROR;
    printf("\n APPMGR_Server_AppShowView -- >TEST 6 \n");
    status = APPMGR_Server_AppShowView( 2 , FALSE);
    CU_ASSERT_EQUAL( status, OK );


    printf("\n APPMGR_Server_AppShowView -- >TEST 7 \n");
    APPMGR_SetApplicationFocus( 2, FALSE );
    APPMGR_SetApplicationState( 2, ApplicationStateRunning );
    APPMGR_SetApplicationVisibility( 2, ApplicationVisibilityHidden );
    status = APPMGR_Server_AppShowView( 2 , FALSE);
    CU_ASSERT_EQUAL( status, OK );    


    APPMGR_SetApplicationFocus(2, FALSE );
    APPMGR_SetApplicationState( 2, ApplicationStateRunning );
    APPMGR_SetApplicationVisibility( 2, ApplicationVisibilityHidden );
    generate_error = APPLIFECYCLE_STUBS_GENERATE_ERROR_2;
    status = APPMGR_Server_AppShowView( 2 , TRUE);
    CU_ASSERT_EQUAL( status, ERROR );
    generate_error = APPLIFECYCLE_STUBS_GENERATE_NO_ERROR;
    
    APPMGR_SetApplicationFocus( 2, FALSE );
    APPMGR_SetApplicationState( 2, ApplicationStateRunning );
    APPMGR_SetApplicationVisibility( 2, ApplicationVisibilityHidden );
    status = APPMGR_Server_AppShowView( 2 , TRUE);
    CU_ASSERT_EQUAL( status, OK );
    

    return;
}


static void CUTest_APPMGR_Internal_KillEngine( void )
{
    STATUS status = ERROR;
    
    generate_error = APPLIFECYCLE_STUBS_GENERATE_ERROR_1;
    status = APPMGR_Internal_KillEngine();
    CU_ASSERT_EQUAL( status, ERROR );
    
    generate_error = APPLIFECYCLE_STUBS_GENERATE_NO_ERROR;
    status = APPMGR_Internal_KillEngine();
    CU_ASSERT_EQUAL( status, OK );

    
	APPMGR_SetApplicationState(1, ApplicationStateStopped);
	APPMGR_SetApplicationFocus(1, FALSE);
	APPMGR_SetApplicationVisibility( 1, ApplicationVisibilityHidden);
    status = APPMGR_Internal_KillEngine();
    CU_ASSERT_EQUAL( status, OK );
}


#ifdef FEATURE_VWS_SUPPORT
static void Test_APPMGR_Internal_getCachedAppInfo( void )
{
    STATUS status = ERROR;
    void *appInfo = NULL;
    ULONG application_handle = 4;
    APPMGR_ApplicationRuntimeInfo application_info={0};

	//ApplicationInfo* APPMGR_Internal_getCachedAppInfo(APPMGR_ApplicationHandle appHandle)    
    appInfo = APPMGR_Internal_getCachedAppInfo(application_handle);
    if(appInfo !=NULL )
    {
        status = OK;
    }
    CU_ASSERT_EQUAL(status, OK);
}
#else
static void Test_APPMGR_Internal_SendCMAFRequestStatus( void )
{
    APPMGR_Request_Reply_Data data;
    ULONG appTag;
    data.status = 0;
    data.appHandle = 1;
    data.requestId = 0;
    //void APPMGR_Internal_SendCMAFRequestStatus(void *appTag, APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *replyData)
    APPMGR_Internal_SendCMAFRequestStatus( NULL, 0, &data );
    
    APPMGR_Internal_SendCMAFRequestStatus(&appTag, 15, &data );
    
}
#endif /*FEATURE_VWS_SUPPORT*/
/* End of file */

