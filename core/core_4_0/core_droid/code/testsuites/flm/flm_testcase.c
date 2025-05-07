/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name         : CORE DROID
*  Task/Module Name     : FLM(File Loader & Manager) Testcases
*  File Name            : flm_TestCase.c
*  Author               : Babu Gowda
*  Originated           : 19/01/2011
*
*  Description          : File Loader & Manager test cases
*
*************************************************************************/
/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "apirtc.h"

/* Intermodule includes */
#include "ip_defs.h"
#include "x37_common.h"
#include "coredbg.h"
#include "FLM.h"
#include "tv_core.h"
#include "rtc.h"
#include "flmint.h"
#include "xtv1_037.h"

/* Intramodule includes */
#include "suite_flm.h"

/* MACRO DECLERATIONS */
/* url to read data */
#define TEST_FLM_READ_DATA_FROM_URL_1   "http://10.201.251.1/Gold.jpg"
#define TEST_FLM_READ_DATA_FROM_URL_2   "http://10.100.56.132/DSC05507.jpg"
#define TEST_FLM_READ_DATA_FROM_URL_3   "http://10.201.251.1/Autumn.jpg"
#define TEST_FLM_READ_DATA_FROM_URL_4   "http://10.201.251.1/14.jpg"

/* number of times open & close to be called */
#define TEST_FLM_OPEN_CLOSE_COUNT       (5)                      

/* in bytes */
#define TEST_FLM_READ_BUFF_SIZE         (75536)

/* in Bytes */
#define TEST_FLM_READ_BUFF_SIZE_RANGE      (1024 * 1024)


/* option count */
#define TEST_FLM_SET_OPTION_COUNT       (3)

/* Semaphore time out value */
#define TEST_FLM_SEM_OS_TIME_OUT_25_SEC         (100 * 25)  /* 25 sec, OSSemPend() will take timeout value in ticks(100 ticks = 1 sec) */

/* STATIC VARIABLE DECLARATIONS */
static FLM_STATUS          f_flm_status;
static FLM_Handle          f_flm_handle;
static FLM_size_t          f_size_buff;
static OS_EVENT *          f_flm_sem_evnt = NULL;


/* STATIC FUNCTION DECLARATIONS */

/* Binary semaphore lock */
static void Test_FLM_SemLock(void);

/* Binary Semaphore unlock */
static void Test_FLM_SemUnLock(void);

/* Function sets the updated values of flm handle and status */
static void Test_FLM_SetUpdatedStatus(FLM_Handle handle, FLM_STATUS status);

/* Functions retrieves the updated values of flm handle and status */
static void Test_FLM_GetUpdatedStatus(FLM_Handle* handle, FLM_STATUS* status);

/* Callback registered for some flm operations */
static void Test_FLM_Callback(FLM_CallbackObject *flm_callback,
                              FLM_STATUS ret_status);

/* Callback registered for flm read data */
static void Test_FLM_ReadDataCallback(FLM_CallbackObject *flm_callback,
                                    FLM_size_t buffer_size,
                                    FLM_STATUS ret_status);

/* Callback registered for flm read header data */
static void Test_FLM_ReadHeaderCallback(FLM_CallbackObject *flm_callback,
                                    FLM_size_t buffer_size,
                                    FLM_STATUS ret_status);

/* Callback registered for FLM_GetInfo */
static void Test_FLM_GetInfoCallback(FLM_CallbackObject *flm_callback,
                                FLM_STATUS ret_status);

/*****************************************************************************
 * Function Name: Test_FLM_SetUpdatedStatus
 *
 * Description  : To set the FLM handle and status to the global variable
 *
 * Param[in]    : handle - flm handle
 * Param[in]    : status - return status
 *
 * Return       : none
 *
 ****************************************************************************/
static void Test_FLM_SetUpdatedStatus(FLM_Handle handle, FLM_STATUS status)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_FLM_SetUpdatedStatus:","handle - %d, status - %d", handle, status));
    
    /* set the FLM handle and status to the global variable */
    f_flm_handle = handle;
    f_flm_status = status;
}


/*****************************************************************************
 * Function Name: Test_FLM_GetUpdatedStatus
 *
 * Description  : To get the FLM handle and status frm global variables in test
 *                case  
 *
 * Param[in/out]: handle - flm handle
 * Param[in/out]: status - return status
 *
 * Return       : none
 *
 ****************************************************************************/
static void Test_FLM_GetUpdatedStatus(FLM_Handle *handle, FLM_STATUS *status)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_FLM_GetUpdatedStatus:","handle - %d, status - %d", handle, status));

    /* get the FLM handle and status from global variables */
    *handle = f_flm_handle;
    *status = f_flm_status;
}


/*****************************************************************************
 * Function Name: Test_FLM_Callback
 *
 * Description  : This callback function gets invoked either after FLM_Open 
 *                or FLM_Close or FLM_SetOpt or FLM_GetInfo
 *
 * Param[in]    : flm_callback - callback object registered for flm operation
 * Param[in]    : ret_status -  return status of the flm operation.
 *
 * Return       : none
 *
 ****************************************************************************/
static void Test_FLM_Callback(FLM_CallbackObject *flm_callback,
                              FLM_STATUS ret_status)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_FLM_Callback:","flm_callback->handle - %d, ret_status - %d",
    flm_callback->handle, ret_status));
    
    Test_FLM_SetUpdatedStatus(flm_callback->handle, ret_status);

    /* Unlock the semaphore */
    CoreDroidSemPost();
}


/*****************************************************************************
 * Function Name: Test_FLM_ReadDataCallback
 *
 * Description  : This callback function gets invoked after FLM_ReadData call
 *
 * Param[in]    : flm_callback  - callback object registered for flm operation
 * Param[in]    : stauts        - return status of the flm operation.
 * Param[in]    : buffer_size   - bytes of data read.
 *
 * Return       : none
 *
 ****************************************************************************/
static void Test_FLM_ReadDataCallback(FLM_CallbackObject *flm_callback,
                                    FLM_size_t buffer_size,
                                    FLM_STATUS ret_status)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_FLM_ReadDataCallback:","flm_callback->handle - %d, ret_status - %d, \
    buffer_size - %d", flm_callback->handle, ret_status, buffer_size));

    /* bufer size is the amount of data read from the URL */
    f_size_buff = buffer_size;
    
    Test_FLM_SetUpdatedStatus(flm_callback->handle, ret_status);
    CoreDroidSemPost();
}


/*****************************************************************************
 * Function Name: Test_FLM_ReadHeaderCallback
 *
 * Description  : This callback function gets invoked after FLM_ReadHeader call
 *
 * Param[in]    : flm_callback  - callback object registered for flm operation
 * Param[in]    : stauts        - return status of the flm operation.
 * Param[in]    : buffer_size   - bytes of data read.
 *
 * Return       : none
 *
 ****************************************************************************/
static void Test_FLM_ReadHeaderCallback(FLM_CallbackObject *flm_callback,
                                    FLM_size_t buffer_size,
                                    FLM_STATUS ret_status)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_FLM_ReadHeaderCallback:","flm_callback->handle - %d, ret_status - %d,\
    buffer_size - %d", flm_callback->handle, ret_status, buffer_size));

    /* bufer size is the amount of data read from the URL */
    f_size_buff = buffer_size;
    
    Test_FLM_SetUpdatedStatus(flm_callback->handle, ret_status);
    CoreDroidSemPost();
}



/*****************************************************************************
 * Function Name: Test_FLM_GetInfoCallback
 *
 * Description  : This callback function gets invoked after FLM_GetInfo call
 *
 * Param[in]    : flm_callback  - callback object registered for flm operation
 * Param[in]    : stauts        - return status of the flm operation.
 * Param[in]    : buffer_size   - bytes of data read.
 *
 * Return       : none
 *
 ****************************************************************************/
static void Test_FLM_GetInfoCallback(FLM_CallbackObject *flm_callback,
                                FLM_STATUS ret_status)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_FLM_GetInfoCallback:","flm_callback->handle - %d, ret_status - %d", 
    flm_callback->handle, ret_status));

    Test_FLM_SetUpdatedStatus(flm_callback->handle, ret_status);
    CoreDroidSemPost();
}
#if 0 /* Using CoreDroidSemPend and CoreDroidSemPost for sem lock and unlock from testsuite.c */
/*****************************************************************************
 * Function Name: Test_FLM_SemLock
 *
 * Description  : Pend on semaphore untill the event is recieved or timeout.
 *
 * Param        : none
 *
 * Return       : none
 *
 ****************************************************************************/
static void Test_FLM_SemLock(void)
{
    UBYTE err;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_FLM_SemLock","entered"));

    /* If semaphore is not yet created we creat it here then will pend */
    if(NULL == f_flm_sem_evnt)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "-----SEM_CREATE","is called in SEM_UNLOCK-----")); 
        f_flm_sem_evnt = OSSemCreate(0);
        OSSemPend(f_flm_sem_evnt, 0, &err);
    }
    /* 
     * If semaphore is already created and pending then will release it here 
     * and reinitialize to NULL 
     */
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LOCK:","is nt NULL so pending it and reinitializing..."));
        OSSemPend(f_flm_sem_evnt, 0, &err);
        f_flm_sem_evnt = NULL;
    }
}


/*****************************************************************************
 * Function Name: Test_FLM_SemUnLock
 *
 * Description  : Post for the semaphore pended.
 *
 * Param        : none
 *
 * Return       : none
 *
 ****************************************************************************/
static void Test_FLM_SemUnLock(void)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_FLM_SemUnLock","entered"));
    
    /* If semaphore is not yet created we creat it here then will pend */
    if(NULL == f_flm_sem_evnt)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "-----SEM_CREATE"," is called in SEM_UNLOCK-----"));
        f_flm_sem_evnt = OSSemCreate(0);
        OSSemPost(f_flm_sem_evnt);
    }
    /* 
     * If semaphore is already created and pending then will release it here 
     * and reinitialize to NULL 
     */
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "UNLOCK:"," is nt NULL so pending it and reinitializing...\n"));
        OSSemPost(f_flm_sem_evnt);
        f_flm_sem_evnt = NULL;
    }
}
#endif

/*****************************************************************************
 *                              SANITY TEST CASES 
 ****************************************************************************/
 
/*****************************************************************************
 * Function Name    : FLM_0001_OpenWithValidParam()
 *
 * Description      : Test to check for FLM_Open with valid parameters  
 *                    [Steps]:
 *                      1) Assign FLM CB object members with valid parameters.
 *                      2) FLM_open is called if returns OK then passed.
 *                      3) otherwise testcase fails.
 *
 * Param[in]        : testcase_id - gives test case id.
 *
 * Return           : status -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0001_OpenWithValidParam(ULONG testcase_id)
{
    FLM_CallbackObject  cb;
    FLM_STATUS          flm_close_status = E_FLM_ERROR;
    FLM_STATUS          flm_open_status = E_FLM_ERROR;
    FLM_STATUS          flm_status = E_FLM_ERROR;
    FLM_Handle          handle;
    STATUS              status = NOT_OK;

    /* Initialize callback object with valid params */
    cb.handle       = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen  = Test_FLM_Callback;
    cb.vft.nfyClose = Test_FLM_Callback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0001_OpenWithValidParam", "testcase_id - %d", testcase_id));

    do {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
    CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC); 

        if(E_FLM_OK == flm_status)
        {
            /* Get updated values of handle and status recieved frm the callback */
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0001_OpenWithValidParam", "FLM_Open: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0001_OpenWithValidParam", "FLM_Open: FAILED****"));
                break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0001_OpenWithValidParam", "FLM_Open: FAILED****"));
            break;
        }
        /* Close FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Close(handle);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* 
            * Get updated values of handle and status recieved from 
            * the callback 
            */
            Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                        E_FLM_ERROR);
            if(E_FLM_OK == flm_close_status)
            {
                /* if FLM session is closed propely then TC is passed */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0001_OpenWithValidParam", "FLM_Close: SUCCESSFUL"));
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0001_OpenWithValidParam", "FLM_Close: FAILED****"));
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0001_OpenWithValidParam", "FLM_Close: FAILED****"));
            break;
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0001_OpenWithValidParam", "status - %d", status));

    return(status);
}


/*****************************************************************************
 * Function Name    : FLM_0002_SetOptWithValidParam()
 *
 * Description      : Test to check for FLM_setopts with valid parameters  
 *                    [Steps]:
 *                      1) Assign FLM CB object members with valid parameters.
 *                      2) optlist is initialized with valid parameters.
 *                      3) FLM_setOpt is called if returns OK then passed.
 *                      4) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0002_SetOptWithValidParam(ULONG testcase_id)
{
    FLM_CallbackObject      cb;
    FLM_OPTION_VALUE_LIST   optList;
    FLM_Handle              handle;
    FLM_STATUS              flm_open_status= E_FLM_ERROR;
    FLM_STATUS              flm_setopt_status= E_FLM_ERROR;
    FLM_STATUS              flm_close_status= E_FLM_ERROR;
    FLM_STATUS              flm_status = E_FLM_ERROR;
    UBYTE                   URL[]= TEST_FLM_READ_DATA_FROM_URL_3;
    FLM_OPTION_VALUE        flmOptValue[MAX_FLM_OPT_SIZE];
    STATUS                  status = NOT_OK;

    /* Initialize callback object with valid params */
    cb.handle       = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen  = Test_FLM_Callback;
    cb.vft.nfyClose = Test_FLM_Callback;
    cb.vft.nfySetOpt= Test_FLM_Callback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0002_SetOptWithValidParam", "testcase_id - %d", testcase_id));

    do {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb); 
    CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* Get updated values of handle and status recieved frm the callback */
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0002_SetoptWithValidParam", "FLM_Open: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0002_SetoptWithValidParam", "FLM_Open: FAILED"));
                break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0002_SetoptsWithValidParam", "FLM_Open: FAILED*****"));
            break;
        }
        optList.count = 1;
        optList.optValues = flmOptValue;
        optList.optValues[optList.count - 1].opt = E_FLM_OPT_URL;
        optList.optValues[optList.count - 1].value =(void *)URL;

        /* Set the FLM options with proper values and URL to read from */
        flm_status = FLM_SetOpt(handle, &optList);
            CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* 
            * Get updated values of handle and status recieved from 
            * the callback 
            */
            Test_FLM_GetUpdatedStatus(&handle, &flm_setopt_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                        E_FLM_ERROR);
            if(E_FLM_OK == flm_setopt_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0002_SetoptWithValidParam", "FLM_SetOpt:SUCCESSFUL"));
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0002_SetoptWithValidParam", "FLM_SetOpt:FAILED****"));
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0002_SetoptWithValidParam", "FLM_SetOpt:FAILED*****"));
            break;
        }
    }while(0);

    if(TEST_FLM_INVALID_FLM_HANDLE != handle)
    {
        /* 
        * Here we will close FLM session if opened otherwise 
        * sebsequent tries for FLM open will fail 
        */
        flm_status = FLM_Close(handle);
                CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* 
            * Close the FLM session and wait for callback by 
            * locking semaphore 
            */
            Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                        E_FLM_ERROR);
            if(E_FLM_OK == flm_close_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE,"FLM_0002_SetoptWithValidParam",
                "FLM_Close:SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE, "FLM_0002_SetoptWithValidParam",
                "FLM_Close: FAILED*****"));
                status = NOT_OK;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
            INS_FILE_LINE, "FLM_0002_SetoptWithValidParam",
            "FLM_Close: FAILED*****"));
            status = NOT_OK;
        }
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0002_SetoptsWithValidParam", " status - %d", status));
    
    return(status);
}

/*****************************************************************************
 *                              VALID PARAMETERS TC's 
 ****************************************************************************/

/*****************************************************************************
 * Function Name    : FLM_0003_SetOptWithValueListOpts()
 *
 * Description      : Test to check FLM_SetOpt option value list with option as
 *                      E_FLM_OPT_RANGE, E_FLM_OPT_ADDLN_HTTP_HDR and 
 *                      E_FLM_OPT_CHUNK_REQD_DURING_ERROR  
 *                    [Steps]:
 *                      1) Assign FLM CB object members with valid parameters.
 *                      2) optlist is initialized with valid parameters and
 *                      3) FLM_setOpt is called repeated with different values
 *                         if returns OK then passed.
 *                      4) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0003_SetOptWithValueListOpts(ULONG testcase_id)
{
    FLM_OPTION_VALUE_LIST   optList;
    FLM_CallbackObject      cb;
    FLM_Handle              handle;
    FLM_STATUS              flm_open_status = E_FLM_ERROR;
    FLM_STATUS              flm_setopt_status = E_FLM_ERROR;
    FLM_STATUS              flm_close_status = E_FLM_ERROR;
    FLM_STATUS              flm_status = E_FLM_ERROR;
    UBYTE                   URL[] = TEST_FLM_READ_DATA_FROM_URL_3;
    FLM_OPTION_VALUE        flmOptValue[MAX_FLM_OPT_SIZE];
    STATUS                  status = NOT_OK;
    FLM_size_t              flm_opt[TEST_FLM_SET_OPTION_COUNT] = {  
                                            E_FLM_OPT_RANGE, 
                                            E_FLM_OPT_ADDLN_HTTP_HDR, 
                                            E_FLM_OPT_CHUNK_REQD_DURING_ERROR};
    FLM_size_t              loop_cnt;
        
    /* Initialize callback object with valid params */
    cb.handle       = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen  = Test_FLM_Callback;
    cb.vft.nfyClose = Test_FLM_Callback;
    cb.vft.nfySetOpt= Test_FLM_Callback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0003_SetOptWithValueListOpts", "testcase_id - %d", testcase_id));

    do {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "FLM_0003_SetOptWithValueListOpts", "FLM_Open: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0003_SetOptWithValueListOpts", "FLM_Open: FAILED*****"));
                break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0003_SetOptWithValueListOpts", "FLM_Open: FAILED*****"));
            break;
        }

        /* 
        * FLM_Setopt is called in loop for 3 different values of 
        * opt (E_FLM_OPT_RANGE, E_FLM_OPT_ADDLN_HTTP_HDR and
        * E_FLM_OPT_CHUNK_REQD_DURING_ERROR)
        */
        for(loop_cnt = 0; loop_cnt < TEST_FLM_SET_OPTION_COUNT; loop_cnt++)
        {
            /* 
                    * at every iteration status is set to NOT_OK 
                    * if any iteration fails then whole TC will fail;
                    */
            status = NOT_OK;

            optList.count = 1;
            optList.optValues = flmOptValue;
            optList.optValues[optList.count - 1].opt = flm_opt[loop_cnt];
            optList.optValues[optList.count - 1].value =(void *)URL;

            /* Set FLM options with proper values and URL to read from */
            flm_status = FLM_SetOpt(handle, &optList);
            CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
            if(E_FLM_OK == flm_status)
            {
                Test_FLM_GetUpdatedStatus(&handle, &flm_setopt_status);
                Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                        E_FLM_ERROR);
                if(E_FLM_OK == flm_setopt_status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE,"FLM_0003_SetOptWithValueListOpts",
                    "FLM_SetOpt:  SUCCESSFUL"));
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE, "FLM_0003_SetOptWithValueListOpts",
                    "FLM_SetOpt:  FAILED*****"));
                    break;
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0003_SetOptWithValueListOpts",
                "FLM_SetOpt:  FAILED*****"));
                break;
            }
        }
    }while(0);
    if(TEST_FLM_INVALID_FLM_HANDLE != handle)
    {
        /* 
        * Here we will close FLM session if opened otherwise sebsequent 
        * tries for FLM open will fail 
        */
        flm_status = FLM_Close(handle);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                        E_FLM_ERROR);
            if(E_FLM_OK == flm_close_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE, "FLM_0003_SetOptWithValueListOpts",
                "FLM_Close: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE, "FLM_0003_SetOptWithValueListOpts",
                "FLM_Close: FAILED*****"));
                status = NOT_OK;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
            INS_FILE_LINE, "FLM_0003_SetOptWithValueListOpts",
            "FLM_Close: FAILED*****"));
            status = NOT_OK;
        }
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0003_SetOptWithValueListOpts", " status %d", status));
    
    return (status);
}


/*****************************************************************************
 *                          Functionality Testcases 
 ****************************************************************************/

/*****************************************************************************
 * Function Name    : FLM_0004_OpenMultipleSessions()
 *
 * Description      : Test to check FLM_Open for mulitple sessions  
 *                    [Steps]:
 *                      1) Assign FLM CB object members with valid parameters.
 *                      2) FLM_Open is called if returns OK then 
 *                      3) again FLM _open is called if returns ERROR 
 *                         or OBJ_POOL is FULL then passed.
 *                      3) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS  FLM_0004_OpenMultipleSessions(ULONG testcase_id)
{
    FLM_CallbackObject      cb[MAX_NUM_FLM_SESSIONS] = {0};
	FLM_CallbackObject      cb1 = {0};
    FLM_Handle              flm_handles[MAX_NUM_FLM_SESSIONS] = {TEST_FLM_INVALID_FLM_HANDLE};
    FLM_STATUS              flm_close_status= E_FLM_ERROR;
    FLM_STATUS              flm_first_open_status = E_FLM_ERROR;
    FLM_STATUS              flm_status= E_FLM_ERROR;
    STATUS                  status = NOT_OK;
	USHORT					loop_cnt = 0;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0004_OpenMultipleSessions", "testcase_id - %d", testcase_id));

	while(loop_cnt < MAX_NUM_FLM_SESSIONS)
	{
		/* Initialize callback object with valid params */
	    cb[loop_cnt].handle       = TEST_FLM_INVALID_FLM_HANDLE;
	    cb[loop_cnt].vft.nfyOpen  = Test_FLM_Callback;
	    cb[loop_cnt].vft.nfyClose = Test_FLM_Callback;
	
	    /* Open FLM session and wait for callback by locking semaphore */
	    flm_status = FLM_Open(&cb[loop_cnt]);
	    CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
	    if(E_FLM_OK == flm_status)
	    {
	        /* Get updated values of handle and status recieved frm the callback */
	        Test_FLM_GetUpdatedStatus(&flm_handles[loop_cnt], &flm_first_open_status);
	        Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
	        if((TEST_FLM_INVALID_FLM_HANDLE != flm_handles[loop_cnt]) && 
	            (E_FLM_OK == flm_first_open_status))
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
	            "FLM_0004_OpenMultipleSessions", " First FLM_Open SUCCESSFUL"));
	        }
	        else
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
	            "FLM_0004_OpenMultipleSessions", " First FLM_Open FAILED"));
	        }
	    }
	    else
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
	        "FLM_0004_OpenMultipleSessions", " First FLM_Open FAILED"));
			break;
	    }
		loop_cnt++;
	}
    /* 
    * Here we try to open one more FLM session without closing the 
    * earlier opened session.
    */
    flm_status = FLM_Open(&cb1);
    if(E_FLM_OBJ_POOL_IS_FULL == flm_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "FLM_0004_OpenMultipleSessions",
        "Second FLM_Open returns E_FLM_OBJ_POOL_IS_FULL"));
        status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0004_OpenMultipleSessions",
            "Second FLM_Open  doesn't return E_FLM_OBJ_POOL_IS_FULL, returns [%u]", flm_status));
    }

    loop_cnt = 0;
    /* 
    * Here we will close FLM session if opened otherwise sebsequent 
    * tries for FLM open will fail 
    */
    while((TEST_FLM_INVALID_FLM_HANDLE != flm_handles[loop_cnt]) && 
        (loop_cnt < MAX_NUM_FLM_SESSIONS))
    {
        /* Close the FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Close(flm_handles[loop_cnt]);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        
        Test_FLM_GetUpdatedStatus(&flm_handles[loop_cnt], &flm_close_status);
        Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
        if(E_FLM_OK == flm_close_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0004_OpenMultipleSessions", "First FLM_Close SUCCESSFUL"));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0004_OpenMultipleSessions", "First FLM_Close FAILED"));
            status = NOT_OK;
			break;
        }
		loop_cnt++;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0004_OpenMultipleSessions", " status %u", status));

    return (status);
}

/*****************************************************************************
 * Function Name    : FLM_0005_OpenCloseInLoop()
 *
 * Description      : Test to check FLM_Open and close in Loop  
 *                    [Steps]:
 *                      1) Assign FLM CB object members with valid parameters.
 *                      2) FLM_Open and FLM_Close are called in loop 
 *                         if successfully returns OK then passed.
 *                      3) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS  FLM_0005_OpenCloseInLoop(ULONG testcase_id)
{
    FLM_CallbackObject  cb;
    FLM_Handle          handle;
    STATUS              status = NOT_OK;
    FLM_STATUS          flm_close_status= E_FLM_ERROR;
    FLM_STATUS          flm_open_status = E_FLM_ERROR;
    FLM_STATUS          flm_status= E_FLM_ERROR;
    ULONG               count = TEST_FLM_OPEN_CLOSE_COUNT;

    /* Initialize callback object with valid params */
    cb.vft.nfyOpen = Test_FLM_Callback;
    cb.vft.nfyClose = Test_FLM_Callback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0005_OpenCloseInLoop", "testcase_id - %d", testcase_id));

    /* FLM_open and Close are called in loop */
    while(count--)
    {
        /* @every iteration status and handle are reset to default values */
        status = NOT_OK;
        cb.handle = TEST_FLM_INVALID_FLM_HANDLE;

        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* 
            * Get updated values of handle and status recieved from 
            * the callback 
            */
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0005_OpenCloseInLoop", "FLM_Open: SUCCESSFUL"));

                /* 
                * Close the FLM session and wait for callback by 
                * locking semaphore 
                */
                flm_status = FLM_Close( handle);
                CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
                if(E_FLM_OK == flm_status)
                {
                    /* 
                    * Get updated values of handle and status recieved frm 
                    * the callback 
                    */
                    Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
                    Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                                E_FLM_ERROR);
                    if(E_FLM_OK == flm_close_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                        INS_FILE_LINE,"FLM_0005_OpenCloseInLoop",
                        "FLM_Close: SUCCESSFUL"));
                        status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                        INS_FILE_LINE,
                        "FLM_0005_OpenCloseInLoop", "FLM_Close: FAILED "));

                        break;
                    }
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0005_OpenCloseInLoop", "FLM_Open: FAILED"));

                break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0005_OpenCloseInLoop", "FLM_Open: FAILED"));
            break;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0005_OpenCloseInLoop", " status %d", status));

    return (status);
}

/*****************************************************************************
 * Function Name    : FLM_0006_ReadData()
 *
 * Description      : Test to check FLM_ReadData with valid parameters  
 *                    [Steps]:
 *                      1) Assign FLM CB object members with valid parameters.
 *                      2) Call FLM_readdata with buffer if successfully 
 *                         returns OK and buffer is has data then passed.
 *                      3) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0006_ReadData(ULONG testcase_id)
{
    FLM_CallbackObject      cb;
    FLM_OPTION_VALUE_LIST   optList;
    FLM_Handle              handle;
    FLM_STATUS              flm_open_status= E_FLM_ERROR;
    FLM_STATUS              flm_setopt_status= E_FLM_ERROR;
    FLM_STATUS              flm_close_status= E_FLM_ERROR;
    FLM_STATUS              flm_readdata_status= E_FLM_ERROR;
    FLM_STATUS              flm_status;
    STATUS                  status = NOT_OK;
    XSTATUS                 extended_err;
    UBYTE                   URL[] = TEST_FLM_READ_DATA_FROM_URL_4;
    char                    buff[TEST_FLM_READ_BUFF_SIZE];
    FLM_size_t              length;
    FLM_OPTION_VALUE        flmOptValue[MAX_FLM_OPT_SIZE];

    /* Initialize callback object with valid params */
    cb.handle           = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen      = Test_FLM_Callback;
    cb.vft.nfyClose     = Test_FLM_Callback;
    cb.vft.nfySetOpt    = Test_FLM_Callback;
    cb.vft.nfyReadData  = Test_FLM_ReadDataCallback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0006_ReadData", "testcase_id - %d", testcase_id));

    do {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);

        if(E_FLM_OK == flm_status)
        {
            /* Get updated values of handle and status recieved frm the callback */
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0006_ReadData", "FLM_Open: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0006_ReadData", "FLM_Open: FAILED*****"));
                break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0006_ReadData", "FLM_Open: FAILED*****"));
            break;
        }

        optList.count = 1;
        optList.optValues = flmOptValue;
        optList.optValues[optList.count - 1].opt = E_FLM_OPT_URL;
        optList.optValues[optList.count - 1].value =(void *)URL;

        /* Set the FLM options with proper values and URL to read from */
        flm_status = FLM_SetOpt(handle, &optList);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* 
            * Get updated values of handle and status recieved froam 
            * the callback 
            */
            Test_FLM_GetUpdatedStatus(&handle, &flm_setopt_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                        E_FLM_ERROR);
            if(E_FLM_OK == flm_setopt_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                          "FLM_0006_ReadData", "FLM_SetOpt: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,INS_FILE_LINE,
                "FLM_0006_ReadData", "FLM_SetOpt: FAILED*****"));
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
            INS_FILE_LINE, "FLM_0006_ReadData",
            "FLM_SetOpt: FAILED*****"));
            break;
        }
        length = sizeof(buff);

        /* Read the data from specified URL */
        flm_status = FLM_ReadData(handle, buff, length);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* 
            * Get updated values of handle and status recieved frm 
            * the callback 
            */
            Test_FLM_GetUpdatedStatus(&handle,&flm_readdata_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                        E_FLM_ERROR);
            if( (E_FLM_OK == flm_readdata_status) ||
                (E_FLM_EOF == flm_readdata_status) ||
                (E_FLM_READ_EOF == flm_readdata_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE, "FLM_0006_ReadData",
                "FLM_ReadData returns E_FLM_EOF/OK"));
                if(f_size_buff)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE, "FLM_0006_ReadData",
                    "size of buff read %d, buff-%s",
                    f_size_buff, buff));
                }                            
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE,"FLM_0006_ReadData",
                "FLM_ReadData return E_FLM_ERROR*****"));

                break;
                
                /*
                *  Not really requierd can be called only when
                *  extended error code is required.
                */
#if 0
                flm_status = 
                FLM_GetExtendedErrorCode(handle,&extended_err);
                if(E_FLM_OK == flm_status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE, "FLM_0006_ReadData",
                    "extendedErrcode-%x", extended_err));
                }
#endif
            }
        }
        else 
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE,"FLM_0006_ReadData",
                "FLM_ReadData return E_FLM_ERROR*****"));
            break;
        }
    }while(0);
    /* 
    * Here we will close FLM session if opened otherwise sebsequent 
    * tries for FLM open will fail 
    */
    if(TEST_FLM_INVALID_FLM_HANDLE != handle)
    {
        flm_status = FLM_Close(handle);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                    E_FLM_ERROR);
            if(E_FLM_OK == flm_close_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE, "FLM_0006_ReadData",
                "FLM_Close: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE, "FLM_0006_ReadData",
                "FLM_Close: FAILED*****"));
                status = NOT_OK;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
            INS_FILE_LINE, "FLM_0006_ReadData",
            "FLM_Close: FAILED*****"));
            status = NOT_OK;
        }
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0006_ReadData", " status %d", status));
    
    return (status);
}


/*****************************************************************************
 *                          INVALID PARAMETERS TC's
 ****************************************************************************/

/*****************************************************************************
 * Function Name    : FLM_0007_OpenWithCBobjNull()
 *
 * Description      : Test to check FLM_Open with FLM_CallbackObject as NULL  
 *                    [Steps]:
 *                      1) Call FLM_open with NULL argument if returns 
 *                         ERROR then passed.
 *                      2) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0007_OpenWithCBobjNull(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    FLM_STATUS flm_status = E_FLM_ERROR;

    testcase_id = testcase_id; /* pc lint 830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0007_OpenWithCBobjNull", "testcase_id - %d", testcase_id));

    /* Try to open FLM session with NULL cb is made */
    flm_status = FLM_Open(NULL);
    if(E_FLM_ERROR == flm_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0007_OpenWithCBobjNull", "FLM_Open returns E_FLM_ERROR"));
        status = OK;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0007_OpenWithCBobjNull", " status %d", status));
    
    return (status);
}


/*****************************************************************************
 * Function Name    : FLM_0008_OpenWithNullCB()
 *
 * Description      : Test to check FLM_Open with NULL callback  
 *                    [Steps]:
 *                      1) Assign FLM CB object for FLM open with NULL.
 *                      2) Call FLM_open if returns ERROR then passed.
 *                      3) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS  FLM_0008_OpenWithNullCB(ULONG testcase_id)
{
    FLM_CallbackObject cb;
    STATUS status = NOT_OK;
    FLM_STATUS flm_status= E_FLM_ERROR;

    /* Assign FLM CB object for FLM open with NULL */
    cb.handle = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen = NULL;
    cb.vft.nfyClose = Test_FLM_Callback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0008_OpenWithNullCB", "testcase_id - %d", testcase_id));

    /* Try to open FLM session is made */
    flm_status = FLM_Open(&cb);
    if(E_FLM_ERROR == flm_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0008_OpenWithNullCB", "FLM_Open returns E_FLM_ERROR"));
        status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "FLM_0008_OpenWithNullCB", "FLM_Open doesn't return E_FLM_ERROR****"));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0008_OpenWithNullCB", " status %d", status));
    
    return (status);
}


/*****************************************************************************
 * Function Name    : FLM_0009_GetInfoWithOptListNull()
 *
 * Description      : Test to check FLM_GetInfo with optionlist as NULL  
 *                    [Steps]:
 *                      1) Assign FLM CB object with valid parameters.
 *                      2) Call FLM_open if returns OK then call FLM_SetOpt.
 *                      3) if it returns OK then call FLM_GetInfo with 
 *                         optList as NULL, if it returns ERROR then passed
 *                      3) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0009_GetInfoWithOptListNull(ULONG testcase_id)
{
    FLM_CallbackObject      cb;
    FLM_OPTION_VALUE_LIST   optList;
    FLM_Handle              handle;
    UBYTE                   URL[] = TEST_FLM_READ_DATA_FROM_URL_3;
    FLM_OPTION_VALUE        flmOptValue[MAX_FLM_OPT_SIZE];
    FLM_STATUS              flm_status;
    FLM_STATUS              flm_open_status= E_FLM_ERROR;
    FLM_STATUS              flm_setopt_status= E_FLM_ERROR;
    FLM_STATUS              flm_close_status= E_FLM_ERROR;
    STATUS                  status = NOT_OK;

    /* Initialize callback object with valid params */
    cb.handle           = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen      = Test_FLM_Callback;
    cb.vft.nfyClose     = Test_FLM_Callback;
    cb.vft.nfySetOpt    = Test_FLM_Callback;
    cb.vft.nfyGetInfo   = Test_FLM_Callback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0009_GetInfoWithOptListNull", "testcase_id - %d", testcase_id));

    do 
    {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* Get updated values of handle and status recieved frm the callback */
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0009_GetInfoWithOptListNull", "FLM_Open: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0009_GetInfoWithOptListNull", "FLM_Open: FAILED*****"));
                break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0009_GetInfoWithOptListNull", "FLM_Open: FAILED*****"));
            break;
        }
        optList.count = 1;
        optList.optValues = flmOptValue;
        optList.optValues[optList.count - 1].opt = E_FLM_OPT_URL;
        optList.optValues[optList.count - 1].value =(void *)URL;

        /* Set the FLM options with proper values and URL to read from */
        flm_status = FLM_SetOpt(handle, &optList);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);

        /* 
        * Get updated values of handle and status recieved from 
        * the callback 
        */
        Test_FLM_GetUpdatedStatus(&handle, &flm_setopt_status);
        Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,E_FLM_ERROR);
        if(E_FLM_OK == flm_setopt_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0009_GetInfoWithOptListNull", "FLM_SetOpt: SUCCESSFUL"));

            /* Try to get the information with NULL optList is made */
            flm_status = FLM_GetInfo(handle, NULL);
            if(E_FLM_OK != flm_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0009_GetInfoWithOptListNull",
                "FLM_GetInfo returns E_FLM_ERROR "));
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0009_GetInfoWithOptListNull",
                "FLM_GetInfo doesn't return E_FLM_ERROR*****"));
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0009_GetInfoWithOptListNull", "FLM_SetOpt: FAILED*****"));
            break;
        }
    }while(0);
    /* 
    * Here we will close FLM session if opened otherwise sebsequent 
    * tries for FLM open will fail 
    */
    if(TEST_FLM_INVALID_FLM_HANDLE != handle)
    {
        flm_status = FLM_Close( handle);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
        Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                    E_FLM_ERROR);
        if(E_FLM_OK == flm_close_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0009_GetInfoWithOptListNull","FLM_Close:SUCCESSFUL"));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
            INS_FILE_LINE, "FLM_0009_GetInfoWithOptListNull",
            "FLM_Close: FAILED*****"));
            status = NOT_OK;                    
        }
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0009_GetInfoWithOptListNull", " status %d", status));
    
    return (status);
}


/*****************************************************************************
 * Function Name    : FLM_0010_SetOptWithValueNull()
 *
 * Description      : Test to check FLM_SetOpt value parameter with NULL value  
 *                    [Steps]:
 *                      1) Assign FLM CB object with valid parameters.
 *                      2) Call FLM_open if returns OK then call FLM_SetOpt.
 *                      3) if it returns NOT_OK then passed
 *                      3) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0010_SetOptWithValueNull(ULONG testcase_id)
{
    STATUS                  status = NOT_OK;
    FLM_CallbackObject      cb;
    FLM_Handle              handle;
    FLM_STATUS              flm_status;
    FLM_STATUS              flm_open_status= E_FLM_ERROR;
    FLM_STATUS              flm_close_status= E_FLM_ERROR;
    FLM_OPTION_VALUE        flmOptValue[MAX_FLM_OPT_SIZE];
    FLM_OPTION_VALUE_LIST   optList;

    /* Initialize callback object with valid params */
    cb.handle           = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen      = Test_FLM_Callback;
    cb.vft.nfyClose     = Test_FLM_Callback;
    cb.vft.nfySetOpt    = Test_FLM_Callback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0010_SetOptWithValueNull", "testcase_id - %d", testcase_id));

    do
    {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);

        /* Get updated values of handle and status recieved frm the callback */
        Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
        Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
        if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
            (E_FLM_OK == flm_open_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0010_SetOptWithValueNull", " FLM_Open returns E_FLM_OK"));
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0010_SetOptWithValueNull", "FLM_Open returns E_FLM_ERROR*****"));
            break;
        }

        optList.count = 1;
        optList.optValues = flmOptValue;
        optList.optValues[optList.count - 1].opt = E_FLM_OPT_URL;
        optList.optValues[optList.count - 1].value = NULL;

        /* Set the FLM options with proper values and URL to read from */
        flm_status = FLM_SetOpt(handle, &optList);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK != flm_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0010_SetOptWithValueNull", "FLM_SetOpt returns E_FLM_ERROR"));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0010_SetOptWithValueNull",
            "FLM_SetOpt doesn't return E_FLM_ERROR*****"));
            break;
        }
    }while(0);
    /* 
    * Here we will close FLM session if opened otherwise sebsequent 
    * tries for FLM open will fail 
    */
    if(TEST_FLM_INVALID_FLM_HANDLE != handle)
    {
        /* 
         * Close the FLM session and wait for callback by 
         * locking semaphore 
         */
        flm_status = FLM_Close( handle);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        /* 
         * Get updated values of handle and status recieved frm 
         * the callback 
         */
        Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
        Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,E_FLM_ERROR);
        if(E_FLM_OK == flm_close_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0010_SetOptWithValueNull", "FLM_Close returns E_FLM_OK"));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0010_SetOptWithValueNull",
            "FLM_Close doesn't return E_FLM_OK*****"));
            status = NOT_OK;
        }
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0010_SetOptWithValueNull", " status %d", status));
    
    return(status);
}


/*****************************************************************************
 * Function Name    : FLM_0011_SetOptWithNullPtr()
 *
 * Description      : Test to check FLM_SetOpt option value list with NULL ptr  
 *                    [Steps]:
 *                      1) Assign FLM CB object with valid parameters.
 *                      2) Call FLM_open if returns OK then call FLM_SetOpt.
 *                      3) if FLM_SetOpt returns NOT_OK then passed
 *                      3) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0011_SetOptWithNullPtr(ULONG testcase_id)
{
    FLM_CallbackObject  cb;
    FLM_Handle          handle;
    FLM_STATUS          flm_status;
    FLM_STATUS          flm_open_status= E_FLM_ERROR;
    FLM_STATUS          flm_close_status= E_FLM_ERROR;
    STATUS              status = NOT_OK;

    /* Initialize callback object with valid params */
    cb.handle           = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen      = Test_FLM_Callback;
    cb.vft.nfyClose     = Test_FLM_Callback;
    cb.vft.nfySetOpt    = Test_FLM_Callback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0011_SetOptWithNullPtr", "testcase_id - %d", testcase_id));

    do
    {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);

        if(E_FLM_OK == flm_status)
        {
            /* Get updated values of handle and status recieved frm the callback */
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0011_SetOptWithNullPtr", " FLM_Open returns E_FLM_OK"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0011_SetOptWithNullPtr", "FLM_Open returns E_FLM_ERROR****"));
                break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0011_SetOptWithNullPtr", " FLM_Open returns E_FLM_ERROR*****"));
            break;
        }
                
        /* Try to set the FLM options with NULL optList is made */
        flm_status = FLM_SetOpt(handle, NULL);
        if((E_FLM_OK != flm_status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0011_SetOptWithNullPtr","FLM_SetOpt retrns E_FLM_ERROR"));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0011_SetOptWithNullPtr",
            "FLM_SetOpt doesn't return E_FLM_ERROR*****"));
            break;
        }
    }while(0);

    /* 
    * Here we will close FLM session if opened otherwise sebsequent 
    * tries for FLM open will fail 
    */
    if(TEST_FLM_INVALID_FLM_HANDLE != handle)
    {
        /* 
        * Close the FLM session and wait for callback by 
        * locking semaphore 
        */
        flm_status = FLM_Close( handle);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* 
            * Get updated values of handle and status recieved frm 
            * the callback 
            */
            Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                        E_FLM_ERROR);
            if(E_FLM_OK == flm_close_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE,"FLM_0011_SetOptWithNullPtr",
                "FLM_Close returns E_FLM_OK"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                INS_FILE_LINE, "FLM_0011_SetOptWithNullPtr",
                "FLM_Close doesn't return E_FLM_OK*****"));
                status = NOT_OK;
            }
        }
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0011_SetOptWithNullPtr", " status %d", status));
    
    return (status);
}


/*****************************************************************************
 * Function Name    : FLM_0012_CloseWithNullCB
 *
 * Description      : Test to check FLM_Close with NULL callback  
 *                    [Steps]:
 *                      1) Assign FLM CB object with NULL for close callback.
 *                      2) Call FLM_open if returns OK then call FLM_Close.
 *                      3) if FLM_close returns ERROR then passed
 *                      3) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0012_CloseWithNullCB(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    FLM_CallbackObject cb;
    FLM_STATUS flm_open_status = E_FLM_ERROR;
    FLM_Handle handle;
    FLM_STATUS flm_status= E_FLM_ERROR;

    /* Set FLM callback object with NULL for close callback */
    cb.handle = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen = Test_FLM_Callback;
    cb.vft.nfyClose = NULL;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0012_CloseWithNullCB", "testcase_id - %d", testcase_id));

    do
    {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* Get updated values of handle and status recieved frm the callback */
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0012_CloseWithNullCB", " FLM_Open SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0012_CloseWithNullCB", "  FLM_Open FAILED*****"));
                break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0012_CloseWithNullCB", "  FLM_Open FAILED*****"));
            break;
        }
        flm_status = FLM_Close(handle);
        if(E_FLM_ERROR == flm_status)
        {
            status = OK;

            /* 
            *  Once test case passes, this is done only to ensure
            *  subsequent FLM_Open are successful.
            */
            cb.vft.nfyClose = Test_FLM_Callback;
            flm_status = FLM_Close(handle);
            CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0012_CloseWithNullCB", "FLM_Close returns E_FLM_ERROR"));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0012_CloseWithNullCB",\
            "FLM_Close doesn't returns E_FLM_ERROR****"));            
        }
    }while(0);
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0012_CloseWithNullCB", " status %d", status));
    
    return(status);
}


/*****************************************************************************
 *                              NEGATIVE TESTCASE 
 ****************************************************************************/

/*****************************************************************************
 * Function Name    : FLM_0013_ReadDataWithNullBuf
 *
 * Description      : Test to check FLM_ReadData with NULL buffer  
 *                    [Steps]:
 *                      1) Assign FLM CB object with valid parameters.
 *                      2) Call FLM_open if returns OK then call.
 *                      3) FLM_ReadData with NULL buffer returns ERROR then 
 *                      4) passed otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0013_ReadDataWithNullBuf(ULONG testcase_id)
{
    FLM_CallbackObject      cb;
    FLM_OPTION_VALUE_LIST   optList;
    FLM_Handle              handle;
    FLM_OPTION_VALUE        flmOptValue[MAX_FLM_OPT_SIZE];
    UBYTE                   URL[] = TEST_FLM_READ_DATA_FROM_URL_3;
    FLM_STATUS              flm_status;
    FLM_STATUS              flm_open_status= E_FLM_ERROR;
    FLM_STATUS              flm_setopt_status= E_FLM_ERROR;
    FLM_STATUS              flm_close_status= E_FLM_ERROR;
    STATUS                  status = NOT_OK;

    /* Initialize callback object with valid params */
    cb.handle           = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen      = Test_FLM_Callback;
    cb.vft.nfyClose     = Test_FLM_Callback;
    cb.vft.nfySetOpt    = Test_FLM_Callback;
    cb.vft.nfyReadData  = Test_FLM_ReadDataCallback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0013_ReadDataWithNullBuf", "testcase_id - %d", testcase_id));

    do
    {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        
        if(E_FLM_OK == flm_status)
        {
            /* Get updated values of handle and status recieved frm the callback */
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0013_ReadDataWithNullBuf", "FLM_Open: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0013_ReadDataWithNullBuf", "FLM_Open: FAILED*****"));
                break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0013_ReadDataWithNullBuf", "FLM_Open: FAILED*****"));
            break;
        }

        optList.count = 1;
        optList.optValues = flmOptValue;
        optList.optValues[optList.count - 1].opt = E_FLM_OPT_URL;
        optList.optValues[optList.count - 1].value =(void *)URL;

        /* Set the FLM options with proper values and URL to read from */
        flm_status = FLM_SetOpt(handle, &optList);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);

        /* 
        * Get updated values of handle and status recieved from 
        * the callback 
        */
        Test_FLM_GetUpdatedStatus(&handle, &flm_setopt_status);
        Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,E_FLM_ERROR);
        if(E_FLM_OK == flm_setopt_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0013_ReadDataWithNullBuf", "FLM_SetOpt: SUCCESSFUL"));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0013_ReadDataWithNullBuf", "FLM_SetOpt: FAILED*****"));
            break;
        }

        /* Try to read data from URL with NULL buffer is made */
        flm_status = FLM_ReadData(handle, NULL,
                                  TEST_FLM_MAX_BUFFER_SIZE);       
        if((flm_status == E_FLM_OK) ||
            (flm_status == E_FLM_EOF) ||
            (flm_status == E_FLM_READ_EOF))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0013_ReadDataWithNullBuf",
            "FLM_ReadData returns E_FLM_OK/EOF*****"));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0013_ReadDataWithNullBuf",
            "FLM_ReadData return E_FLM_ERROR"));
            status = OK;
        }       
    }while(0);
    /* 
    * Here we will close FLM session if opened otherwise sebsequent 
    * tries for FLM open will fail 
    */
    if(TEST_FLM_INVALID_FLM_HANDLE != handle)
    {
        /* 
        * Close the FLM session and wait for callback by 
        * locking semaphore 
        */
        flm_status = FLM_Close( handle);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);

        /* 
        * Get updated values of handle and status recieved from 
        * the callback 
        */
        Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
        Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                  E_FLM_ERROR);
        if(E_FLM_OK == flm_close_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0013_ReadDataWithNullBuf", "FLM_Close: SUCCESSFUL"));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "FLM_0013_ReadDataWithNullBuf", "FLM_Close: FAILED****"));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
    "FLM_0013_ReadDataWithNullBuf", "status - %d", status));
    
    return(status);
}



/*****************************************************************************
 * Function Name    : FLM_0014_ReadDataRange()
 *
 * Description      : Test to check FLM_ReadData with range response.  
 *                    [Steps]:
 *                      1) Assign FLM CB object members with valid parameters.
 *                      2) Call FLM_readdata with buffer if successfully 
 *                         returns OK and buffer is has data then passed.
 *                      3) otherwise testcase fails.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0014_ReadDataRange(ULONG testcase_id)
{
    FLM_CallbackObject      cb = {0};
    FLM_OPTION_VALUE_LIST   optList = {0};
    FLM_Handle              handle = 0;
    FLM_STATUS              flm_open_status= E_FLM_ERROR;
    FLM_STATUS              flm_setopt_status= E_FLM_ERROR;
    FLM_STATUS              flm_close_status= E_FLM_ERROR;
    FLM_STATUS              flm_readdata_status= E_FLM_ERROR;
    FLM_STATUS              flm_status = E_FLM_ERROR;
    STATUS                  status = NOT_OK;
    XSTATUS                 extended_err;
    UBYTE                   URL[] = TEST_FLM_READ_DATA_FROM_URL_2;
    FLM_size_t              length = 0;
    FLM_OPTION_VALUE        flmOptValue[MAX_FLM_OPT_SIZE] = {0};
    UBYTE                   *range[] = {"0-1499999", "1500000-"};
    int                     i = 0;
    char                    *pread_buf = NULL;

    pread_buf = (char *) PseudoMalloc(sizeof(char) * TEST_FLM_READ_BUFF_SIZE_RANGE);

    /* Initialize callback object with valid params */
    cb.handle           = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen      = Test_FLM_Callback;
    cb.vft.nfyClose     = Test_FLM_Callback;
    cb.vft.nfySetOpt    = Test_FLM_Callback;
    cb.vft.nfyReadData  = Test_FLM_ReadDataCallback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "FLM_0014_ReadDataRange", "testcase_id - %d", testcase_id));
    
    do
    {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);

        if(E_FLM_OK == flm_status)
        {
            /* Get updated values of handle and status recieved frm the callback */
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0014_ReadDataRange", "FLM_Open: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0014_ReadDataRange", "FLM_Open: FAILED*****"));
                break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "FLM_0014_ReadData", "FLM_Open: FAILED*****"));
            break;
        }
        optList.count = 1;
        optList.optValues = flmOptValue;
        optList.optValues[0].opt = E_FLM_OPT_URL;
        optList.optValues[0].value =(void *)URL;

        /* Set the FLM options with proper values and URL to read from */
        flm_status = FLM_SetOpt(handle, &optList);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* 
            * Get updated values of handle and status recieved froam 
            * the callback 
            */
            Test_FLM_GetUpdatedStatus(&handle, &flm_setopt_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if(E_FLM_OK != flm_setopt_status) 
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                  "FLM_0014_ReadDataRange", "FLM_SetOpt: FAILED*****"));
                status = NOT_OK;
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,INS_FILE_LINE,
                "FLM_0014_ReadData", "FLM_SetOpt: FAILED*****"));
            status = NOT_OK;
            break;
        }
        for(i = 0; i < 2; i++)
        {
            flm_readdata_status = E_FLM_OK;
            optList.optValues[0].opt = E_FLM_OPT_RANGE;
            optList.optValues[0].value =(void *)range[i];

            /* Set the FLM options with proper values and URL to read from */
            flm_status = FLM_SetOpt(handle, &optList);
            CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
            if(E_FLM_OK == flm_status)
            {
                /* 
                * Get updated values of handle and status recieved froam 
                * the callback 
                */
                Test_FLM_GetUpdatedStatus(&handle, &flm_setopt_status);
                Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                E_FLM_ERROR);
                if(E_FLM_OK != flm_setopt_status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "FLM_0014_ReadDataRange", "FLM_SetOpt: FAILED"));
                    status = NOT_OK;
                    break;
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0014_ReadDataRange", "FLM_SetOpt: FAILED"));
                status = NOT_OK;
                break;  
            }
            length = TEST_FLM_READ_BUFF_SIZE_RANGE;

            while ((flm_readdata_status != E_FLM_EOF) && (E_FLM_READ_EOF != flm_readdata_status))
            {
                /* Read the data from specified URL */
                flm_status = FLM_ReadData(handle, pread_buf, length);
                CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
                if(E_FLM_OK == flm_status)
                {
                    /* 
                    * Get updated values of handle and status recieved frm 
                    * the callback 
                    */
                    Test_FLM_GetUpdatedStatus(&handle,&flm_readdata_status);
                    Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                            E_FLM_ERROR);
                    if( (E_FLM_OK == flm_readdata_status) ||
                        (E_FLM_EOF == flm_readdata_status) ||
                            (E_FLM_READ_EOF == flm_readdata_status))
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                            INS_FILE_LINE, "FLM_0014_ReadDataRange",
                            "FLM_ReadData returns E_FLM_EOF/OK: %d", flm_readdata_status));

                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                                INS_FILE_LINE, "FLM_0014_ReadDataRange",
                                "size of buff read %d", f_size_buff));
                        
                        status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                            INS_FILE_LINE,"FLM_0014_ReadDataRange",
                            "FLM_ReadData return E_FLM_ERROR*****"));
                        status = NOT_OK;
                        break;
                    }
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                            INS_FILE_LINE, "FLM_0014_ReadDataRange",
                            "FLM_SetOpt: FAILED*****"));
                    status = NOT_OK;
                    break;
                }
            }
            if(NOT_OK == status)
                break;
        }
    }while(0);

    /* 
    * Here we will close FLM session if opened otherwise sebsequent 
    * tries for FLM open will fail 
    */
    if(TEST_FLM_INVALID_FLM_HANDLE != handle)
    {
        flm_status = FLM_Close(handle);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                E_FLM_ERROR);
            if(E_FLM_OK == flm_close_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE, "FLM_0014_ReadDataRange",
                    "FLM_Close: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE, "FLM_0014_ReadDataRange",
                    "FLM_Close: FAILED*****"));
                status = NOT_OK;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE, "FLM_0014_ReadDataRange",
                    "FLM_Close: FAILED*****"));
            status = NOT_OK;
        }
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "FLM_0014_ReadDataRange", " status %u", status));

    PseudoFree(pread_buf);
    return (status);
}


/*****************************************************************************
 * Function Name    : FLM_0015_ReadDataRangeContentLength()
 *
 * Description      : Test to check FLM_ReadData with range response.  
 *                    [Steps]:
 *                      1) Assign FLM CB object members with valid parameters.
 *                      2) open flm session, 
 *                      3) set options URL, HTTP Content Range for the session
 *                      4)Call FLM_ReadHeader with buffer if successfully 
 *                         returns OK and buffer is has data then passed.
 *                      5) Get content length using FLM_getInfo(E_FLM_INFO_CONTENT_LENGTH_DOWNLOAD).
 *                      6) If Success allocate buffer of size content length and read conntent using FLM_ReadData 
 *                          Till Final Chunk acquired.
 *
 * Param[in]        : ULONG testcase_id, gives test case id.
 *
 * Return           : STATUS -  OK On Success
 *                              NOT_OK on Failure
 *                  
 ****************************************************************************/
STATUS FLM_0015_ReadDataRangeContentLength(ULONG testcase_id)
{
    FLM_CallbackObject      cb = {0};
    FLM_OPTION_VALUE_LIST   optList = {0};
    FLM_OPTION_VALUE        flmOptValue[MAX_FLM_OPT_SIZE];
    FLM_INFO_VALUE_LIST     infoList = {0};
    FLM_INFO_VALUE          infoValues = {0};
    char                    buff[1024];
    FLM_Handle              handle = 0;
    FLM_STATUS              flm_open_status= E_FLM_ERROR;
    FLM_STATUS              flm_setopt_status= E_FLM_ERROR;
    FLM_STATUS              flm_close_status= E_FLM_ERROR;
    FLM_STATUS              flm_readdata_status= E_FLM_ERROR;
    FLM_STATUS              flm_status = E_FLM_ERROR;
    STATUS                  status = NOT_OK;
    XSTATUS                 extended_err;
    UBYTE                   URL[] = TEST_FLM_READ_DATA_FROM_URL_2;
    FLM_size_t              length = 0;
    UBYTE                   *range[] = {"0-1499999", "1500000-"};
    int                     i = 0;
    char                    *pread_buf = NULL;
    ULONG                   download_len = 0;
    
    infoList.count = 1;
    infoList.infoValues = &infoValues;
    infoList.infoValues->info = E_FLM_INFO_CONTENT_LENGTH_DOWNLOAD;
    infoList.infoValues->value = (void *) &download_len;

    /* Initialize callback object with valid params */
    cb.handle           = TEST_FLM_INVALID_FLM_HANDLE;
    cb.vft.nfyOpen  = Test_FLM_Callback;
    cb.vft.nfyClose = Test_FLM_Callback;
    cb.vft.nfySetOpt    = Test_FLM_Callback;
    cb.vft.nfyReadData      = Test_FLM_ReadDataCallback;
    cb.vft.nfyReadHeader    = Test_FLM_ReadHeaderCallback;
    cb.vft.nfyGetInfo       = Test_FLM_GetInfoCallback;

    testcase_id = testcase_id; /* pcLint ErrNo:830 */

    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
            "FLM_0015_ReadDataRangeContentLength", "testcase_id - %d", testcase_id));

    do
    {
        /* Open FLM session and wait for callback by locking semaphore */
        flm_status = FLM_Open(&cb);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* Get updated values of handle and status recieved frm the callback */
            Test_FLM_GetUpdatedStatus(&handle, &flm_open_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE, E_FLM_ERROR);
            if((TEST_FLM_INVALID_FLM_HANDLE != handle) && 
                    (E_FLM_OK == flm_open_status))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0015_ReadDataRangeContentLength", "FLM_Open: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0015_ReadDataRangeContentLength", "FLM_Open: FAILED*****"));
                    status = NOT_OK;
                    break;
            }
        }
        /* Return status of FLM open itself is NOT_OK so failed */
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "FLM_0015_ReadDataRangeContentLength", "FLM_Open: FAILED*****"));
            status = NOT_OK;
            break;
        }
        optList.count = 1;
        optList.optValues = flmOptValue;
        optList.optValues[0].opt = E_FLM_OPT_URL;
        optList.optValues[0].value =(void *)URL;

        /* Set the FLM options with proper values and URL to read from */
        flm_status = FLM_SetOpt(handle, &optList);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            /* 
            * Get updated values of handle and status recieved froam 
            * the callback 
            */
            Test_FLM_GetUpdatedStatus(&handle, &flm_setopt_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                            E_FLM_ERROR);
            if(E_FLM_OK != flm_setopt_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "FLM_0015_ReadDataRangeContentLength", "FLM_SetOpt: FAILED******"));

                status = NOT_OK;
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,INS_FILE_LINE,
                "FLM_0015_ReadDataRangeContentLength", "FLM_SetOpt: FAILED*****"));
            status = NOT_OK;
            break;
        }

        for(i = 0; i < 2; i++)
        {
            flm_readdata_status = E_FLM_OK;
            optList.optValues[0].opt = E_FLM_OPT_RANGE;
            optList.optValues[0].value =(void *)range[i];

            /* Set the FLM options with proper values and URL to read from */
            flm_status = FLM_SetOpt(handle, &optList);
            CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
            if(E_FLM_OK == flm_status)
            {
                /* 
                * Get updated values of handle and status recieved froam 
                * the callback 
                */
                Test_FLM_GetUpdatedStatus(&handle, &flm_setopt_status);
                Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                E_FLM_ERROR);
                if(E_FLM_OK != flm_setopt_status)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "FLM_0015_ReadDataRangeContentLength", "FLM_SetOpt RANGE : FAILED****"));
                    status = NOT_OK;
                    break;
                }

            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,INS_FILE_LINE,
                    "FLM_0015_ReadDataRangeContentLength", "FLM_SetOpt: FAILED*****"));
                status = NOT_OK;
                break;
            }
            flm_status = FLM_ReadHeader(handle, buff, TEST_FLM_READ_BUFF_SIZE);
            CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
            if(E_FLM_OK != flm_status)
            {
                /* 
                * Get updated values of handle and status recieved frm 
                * the callback 
                */
                Test_FLM_GetUpdatedStatus(&handle,&flm_readdata_status);
                Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                            E_FLM_ERROR);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "FLM_0015_ReadDataRangeContentLength", "FLM_ReadHeader : FAILURE"));
                status = NOT_OK;
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "FLM_0015_ReadDataRangeContentLength", "FLM_ReadHeader : SUCCESSFUL"));

            flm_status = FLM_GetInfo(handle, &infoList);
            CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
            if(E_FLM_OK != flm_status)
            {
                /* 
                * Get updated values of handle and status recieved frm 
                * the callback 
                */
                Test_FLM_GetUpdatedStatus(&handle,&flm_readdata_status);
                Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                            E_FLM_ERROR);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "FLM_0015_ReadDataRangeContentLength", "FLM_GetInfo : FAILURE"));
                status = NOT_OK;
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "FLM_0015_ReadDataRangeContentLength", "FLM_GetInfo : SUCCESSFUL"));
            
            pread_buf = (char *) PseudoMalloc(sizeof(char) * download_len);
            length = download_len;

            while ((E_FLM_EOF != flm_readdata_status) && (E_FLM_READ_EOF != flm_readdata_status))
            {
                /* Read the data from specified URL */
                flm_status = FLM_ReadData(handle, pread_buf, length);
                CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
                if(E_FLM_OK == flm_status)
                {
                    /* 
                    * Get updated values of handle and status recieved frm 
                    * the callback 
                    */
                    Test_FLM_GetUpdatedStatus(&handle,&flm_readdata_status);
                    Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
                                            E_FLM_ERROR);
                    if( (E_FLM_OK == flm_readdata_status) ||
                    (E_FLM_EOF == flm_readdata_status) ||
                    (E_FLM_READ_EOF == flm_readdata_status))
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                            INS_FILE_LINE, "FLM_0015_ReadDataRangeContentLength",
                            "FLM_ReadData returns E_FLM_EOF/OK: %d", flm_readdata_status));
                        if(f_size_buff)
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                                INS_FILE_LINE, "FLM_0015_ReadDataRangeContentLength",
                                "size of buff read %d",
                            f_size_buff));
                        }                            
                        status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                            INS_FILE_LINE,"FLM_0015_ReadDataRangeContentLength",
                            "FLM_ReadData return E_FLM_ERROR*****"));
                        status = NOT_OK;
                        break;
                    }
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE, "FLM_0015_ReadDataRangeContentLength",
                    "FLM_SetOpt: FAILED*****"));
                    status = NOT_OK;
                    break;
                }
            }
            PseudoFree(pread_buf);
            if(NOT_OK == status)
                break;
        }
    }while(0);
    /* 
    * Here we will close FLM session if opened otherwise sebsequent 
    * tries for FLM open will fail 
    */
    if(TEST_FLM_INVALID_FLM_HANDLE != handle)
    {
        flm_status = FLM_Close(handle);
        CoreDroidSemPend(TEST_FLM_SEM_OS_TIME_OUT_25_SEC);
        if(E_FLM_OK == flm_status)
        {
            Test_FLM_GetUpdatedStatus(&handle, &flm_close_status);
            Test_FLM_SetUpdatedStatus(TEST_FLM_INVALID_FLM_HANDLE,
            E_FLM_ERROR);
            if(E_FLM_OK == flm_close_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE, "FLM_0015_ReadDataRangeContentLength",
                    "FLM_Close: SUCCESSFUL"));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE, "FLM_0015_ReadDataRangeContentLength",
                    "FLM_Close: FAILED*****"));
                status = NOT_OK;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT,
                    INS_FILE_LINE, "FLM_0015_ReadDataRangeContentLength",
                    "FLM_Close: FAILED*****"));
            status = NOT_OK;
        }
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "FLM_0015_ReadDataRangeContentLength", " status %d", status));

    return (status);
}
