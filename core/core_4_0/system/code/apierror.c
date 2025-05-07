/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  GET
*  Task/Module Name    :  CORE System
*  File Name           :  apierror.c
*  Author              :  Susant Rathod
*  Originated          :  06/11/08
*
*  Description         :  Diagnostic Error Code Interfaces Implementation.
*                         Two API's are provided, one for getting error code
*                         information and other for setting error code
*                         information.
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <assert.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apierror.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coredbg.h"
#include "diagerror.h"
#include "rtc.h"

/* Semaphore to control the error code access */
static OS_EVENT *error_code_sem = NULL;

/* Arrary to hold list of all error codes */
static ULONG error_code_list[MAX_NUM_OF_DIAG_ERROR_TYPE + 1] = {DIAG_NO_ERROR};
static NDS_TIME error_time_list[MAX_NUM_OF_DIAG_ERROR_TYPE + 1] = {{0}};

static STATUS GetDiagErrorInfo(DIAG_ERROR_TYPE error_type,
                               DIAG_ERROR_INFO * error_info);
  
static int ExtractErrorType(ULONG error_code);       
static void InitErrorSemaphore(void);


static int ExtractErrorType(ULONG error_code)
{
    ULONG error_base = 0;
    int error_type = (int )UNKNOWN_ERROR_TYPE;

    error_base = error_code & DIAG_ERROR_TYPE_MASK;
    switch(error_base)
    {
        case OCT_ACQUISITION_BASE:
        {
            error_type = (int )OCT_ACQUISITION;
            break;
        }
        case CONF_DOC_ACQUISITION_BASE:
        {
            error_type = (int )CONF_DOC_ACQUISITION;
            break;
        }
        case LOCALISE_BASE:
        {
            error_type = (int )LOCALISATION;
            break;
        }
        case OIG_BASE:
        {
            error_type = (int )OIG;
            break;
        }
        case VOD_SERVICE_GROUP_ID_ACQUISITION_BASE:
        {
            error_type = (int )SERVICE_GROUP_ID_ACQUISITION;
            break;
        }
        case SGW_BASE:
        {
            error_type = (int )SGW_COMM;
            break;
        }        
        case XTVS_BASE:
        {
            error_type = (int )XTVS_COMM;
            break;
        }
        case SRM_BASE:
        {
            error_type = (int )SRM_COMM;
            break;
        }
        case VOD_SERVER_COMM_BASE:
        {
            error_type = (int )VOD_SERVER_COMM;
            break;
        }
        case VOD_GEN_BASE:
        {
            error_type = (int )VOD_GENERAL;
            break;
        }
        case NETWORK_COMM_ERROR:
        {
            error_type = (int )NETWORK_COMM;
            break;
        }
        case HTTP_GENERAL_ERROR:
        {
            error_type = (int )HTTP_GENERAL;
            break;
        }

        default:
        {
            break;
        }
    }

    return error_type;
}

/************************************************************************************
 *  Function Name : APIGetDiagErrorInfo
 *  Description   : Gets the Error information for the specified error type.
 *
 *  Parameters    : Input  : DIAG_ERROR_TYPE error_type
 *                  Output : DIAG_ERROR_INFO * error_info
 *                  Input  : size  - size of error_info structure and returns number
                            of structures filled
 *  Changes       :
 *  Returns       : OK on success
 *                  NOT_OK on failure
 *                  ILLEGAL_PARAMETER on parameter error
 *
 ************************************************************************************/
STATUS APIGetDiagErrorInfo(DIAG_ERROR_TYPE error_type,
                           DIAG_ERROR_INFO * error_info,UBYTE * size)
{
    STATUS status = NOT_OK;

    if( (NULL == size) || (NULL == error_info) )
    {
        LAST_ERROR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDiagErrorInfo", \
                    "ILLEGAL INPUT PARAMETER"));
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        status = GetDiagErrorInfo(error_type, error_info);
        *size = 1;
    }

    return status;
}

 /*******************************************************************************
 *
 *  Function Name : InitErrorSemaphore
 *  Description   : Initialise the Semaphore used for error_code_list access
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void InitErrorSemaphore(void)
{
    error_code_sem = OSSemCreate(1);
    if(NULL == error_code_sem)
    {
        LAST_ERROR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "InitErrorSemaphore", \
                    "Unable to create error_code_sem in apierror.c"));
    }
}

/*******************************************************************************
 *  Function Name : GetDiagErrorInfo
 *  Description   : Gets the Error information for the specified error type.
 *
 *  Parameters    : Input  : DIAG_ERROR_TYPE error_type
 *                  Output : DIAG_ERROR_INFO * error_info
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  NOT_OK on failure
 *                  ILLEGAL_PARAMETER on parameter error
 * ******************************************************************************/
STATUS GetDiagErrorInfo(DIAG_ERROR_TYPE error_type,
                        DIAG_ERROR_INFO * error_info)
{
    STATUS status = NOT_OK;

    do
    {
        if(NULL == error_info)
        {
            status = ILLEGAL_PARAMETER;
            LAST_ERROR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "StoreDiagErrorInfo", \
                         "Invalid input parameter"));            
            break;
        }

        if( (error_type >= OCT_ACQUISITION) && (error_type < MAX_NUM_OF_DIAG_ERROR_TYPE) )
        {
            error_info->error_code = error_code_list[error_type];
            memcpy(&(error_info->error_time),&error_time_list[error_type],sizeof(NDS_TIME));
            status = OK;
            break;
        }

    }while(FALSE);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : StoreDiagErrorInfo
 *  Description   : Stores the error information for the specifed error type
 *                  Also used to resetting the error information.
 *
 *  Parameters    : Input : DIAG_ERROR_TYPE error_type
 *                  Input : DIAG_ERROR_INFO * error_info
 *                  Input : UBYTE size
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  NOT_OK on failure
 *                  ILLEGAL_PARAMETER on parameter error
 *
 ******************************************************************************/
STATUS StoreDiagErrorInfo(DIAG_ERROR_TYPE error_type,
                          DIAG_ERROR_INFO * error_info,
                          UBYTE size)
{
   STATUS status = NOT_OK;
   UBYTE err;
   NDS_TIME reported_error_time;
   NDS_TIME * p_reported_time = &reported_error_time;

   do
   {
        if( (error_type < OCT_ACQUISITION) || (error_type >= MAX_NUM_OF_DIAG_ERROR_TYPE) )
        {
            LAST_ERROR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "StoreDiagErrorInfo", \
                         "Invalid input parameter"));
            break;
        }

        if(error_code_sem == NULL)
        {
            InitErrorSemaphore();
        }

       if( (0 == error_info->error_time.mjd)
          && (0 == error_info->error_time.mutc))
       {
            GetUtcNdsCurrentTime(&reported_error_time);
       }
       else
       {
            memcpy(p_reported_time, &(error_info->error_time), sizeof(NDS_TIME));
       }

       OSSemPend(error_code_sem, OS_NO_TIMEOUT, &err);
       error_code_list[error_type] = error_info->error_code;
       memcpy(&error_time_list[error_type],p_reported_time,sizeof(NDS_TIME));
       
       /* Reset the Last error code only if the previously stored last error is rectified
        * Check the error type of previosuly stored last error code for above case
        */ 
       if(DIAG_NO_ERROR == error_info->error_code)
       {
           if(ExtractErrorType(error_code_list[(int)LAST_ERROR_CODE]) == error_type) 
           {
               error_code_list[LAST_ERROR_CODE] = error_info->error_code;
               memcpy(&error_time_list[LAST_ERROR_CODE],p_reported_time,sizeof(NDS_TIME));
           }
       }
       else
       {
           error_code_list[LAST_ERROR_CODE] = error_info->error_code;        
           memcpy(&error_time_list[LAST_ERROR_CODE],p_reported_time,sizeof(NDS_TIME));           
       }       

       OSSemPost(error_code_sem);
       status = OK;
       
   }while(FALSE);
   
   return status;
}
/*******************************************************************************
 *  Function Name : APIStoreDiagErrorInfo
 *  Description   : Stores the error information for the specifed error type
 *                  Also used to resetting the error information.
 *
 *  Parameters    : Input : DIAG_ERROR_TYPE error_type
 *                  Input : DIAG_ERROR_INFO * error_info
 *                  Input : UBYTE size
 *
 *  Changes       :
 *  Returns       : OK on success
 *                  NOT_OK on failure
 *                  ILLEGAL_PARAMETER on parameter error
 *
 ******************************************************************************/

STATUS APIStoreDiagErrorInfo(DIAG_ERROR_TYPE error_type,
                             DIAG_ERROR_INFO * error_info,
                             UBYTE size)
{
    STATUS return_status = NOT_OK;

    if( (error_type > UNKNOWN_ERROR_TYPE) && (error_type < MAX_NUM_OF_DIAG_ERROR_TYPE) )
    {
        return_status = StoreDiagErrorInfo(error_type, error_info , size);
    }

    return return_status;
}

