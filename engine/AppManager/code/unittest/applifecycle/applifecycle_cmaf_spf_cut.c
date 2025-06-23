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
//extern uint8_t getnode_null =0;

uint8_t isExternal = TRUE;


static void Cunit_AppLifeCycle_TestSuite( void );

static int CUnit_applifecycle_init_suite( void );
static int CUnit_applifecycle_clean_suite( void );



static void Test_APPMGR_Client_AppLaunch( void );
static void Test_APPMGR_Client_AppDestroy( void );
static void Test_APPMGR_Client_AppList( void );
static void Test_APPMGR_Client_AppGetRuntimeInfo( void );




static int CUnit_applifecycle_init_suite( void )
{
    STATUS status = ERROR;
    ApplicationInfo     *appInfo      = NULL;
    ULONG application_array[10]={0};
    ULONG nb_applications = 10;
    ULONG appHandle = 0;

    
    APPMGR_InitAppList( );

    
    status = APPMGR_Client_AppList(&application_array,&nb_applications);
    //CU_ASSERT_EQUAL(status, OK);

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

    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Client_AppLaunch", Test_APPMGR_Client_AppLaunch );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Client_AppDestroy", Test_APPMGR_Client_AppDestroy );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Client_AppList", Test_APPMGR_Client_AppList );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGR_Client_AppGetRuntimeInfo", Test_APPMGR_Client_AppGetRuntimeInfo );
    



}

static void Test_APPMGR_Client_AppLaunch( void )
{
    STATUS status = ERROR;
	ULONG appHandle;
    //STATUS APPMGR_Client_AppLaunch (ULONG requestId, ULONG appHandle)
    
    status = APPMGR_Client_AppLaunch(1,1234);
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
    
    status = APPMGR_Client_AppLaunch(1,2);
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALID_APPSTATE);

    generate_error =1;
    status = APPMGR_Client_AppLaunch(1,3);
    generate_error =118;
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALID_APPSTATE);

    generate_error =6;
    status = APPMGR_Client_AppLaunch(1,3);
    generate_error =118;
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALID_APPSTATE);

    
    generate_error =3;
    status = APPMGR_Client_AppLaunch(1,3);
    generate_error =118;
    CU_ASSERT_EQUAL(status, ERROR);

    generate_error =4;
    status = APPMGR_Client_AppLaunch(1,7);
    generate_error =118;
    CU_ASSERT_EQUAL(status, OK);

    APPMGR_SetApplicationState(3, ApplicationStateStopped);
    status = APPMGR_Client_AppLaunch(1,3);
    CU_ASSERT_EQUAL(status, OK);	

}


static void Test_APPMGR_Client_AppDestroy( void )
{
    STATUS status = ERROR;
	ULONG appHandle;
	ULONG requestId = 1;
	//STATUS APPMGR_Client_AppDestroy (ULONG requestId, ULONG appHandle)
	generate_error =0;
    status = APPMGR_Client_AppDestroy(1,1234);
    CU_ASSERT_EQUAL(status, ERROR);
    generate_error =118;

    APPMGR_SetApplicationState(3, ApplicationStateStopped);
    status = APPMGR_Client_AppDestroy(1,3);
    CU_ASSERT_EQUAL(status, ERROR);

    
    APPMGR_SetApplicationState(3, ApplicationStateRunning);
    status = APPMGR_Client_AppDestroy(1,3);
    CU_ASSERT_EQUAL(status, OK);
}
static void Test_APPMGR_Client_AppList( void )
{
    STATUS status = ERROR;
    ULONG application_array[10]={0};
    ULONG nb_applications = 0;

    //STATUS APPMGR_Client_AppList(APPMGR_ApplicationHandle *application_array, ULONG *nb_applications)
    status = APPMGR_Client_AppList(NULL,NULL);
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

    status = APPMGR_Client_AppList(&application_array,NULL);
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

    
    status = APPMGR_Client_AppList(&application_array,&nb_applications);
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

    generate_error =5;
    nb_applications=56;
    status = APPMGR_Client_AppList(&application_array,&nb_applications);
    generate_error =0;
    CU_ASSERT_EQUAL(status, ERROR);

    status = APPMGR_Client_AppList(&application_array,&nb_applications);
    CU_ASSERT_EQUAL(status, OK);

}
static void Test_APPMGR_Client_AppGetRuntimeInfo( void )
{
    STATUS status = ERROR;
    void *appInfo = NULL;
    ULONG application_handle =3;
    APPMGR_ApplicationRuntimeInfo application_info={0};
    ULONG requestId =1;

    //STATUS APPMGR_Client_AppGetRuntimeInfo(APPMGR_ApplicationHandle application_handle, APPMGR_ApplicationRuntimeInfo*  application_info)
    
    status = APPMGR_Client_AppGetRuntimeInfo(application_handle,NULL);
    CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

    
    status = APPMGR_Client_AppGetRuntimeInfo(application_handle,&application_info);
    CU_ASSERT_EQUAL(status, OK);

    //ApplicationInfo* APPMGR_Internal_getCachedAppInfo(APPMGR_ApplicationHandle appHandle)
    status = ERROR;
    appInfo = APPMGR_Internal_getCachedAppInfo(application_handle);
    if(appInfo !=NULL )
    {
        status = OK;
    }
    CU_ASSERT_EQUAL(status, OK);

    //void APPMGR_Internal_notifyClient(STATUS status, ApplicationInfo* installedApp, ULONG requestId)
    APPMGR_Internal_notifyClient(status, appInfo,requestId);
    
    status = ERROR;
    APPMGR_Internal_notifyClient(status, appInfo,requestId);

}


/* End of file */

