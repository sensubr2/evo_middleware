/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider
*  Task/Module Name    : SP
*  File Name           : vwss_sp.c
*  Author              : Naveen 
*  Originated          : 7-Apr-2015
*
*  Description         : This file provides the interfaces for initialization/
*                           termination of legacy service provider module
*
******************************************************************************/

/* include files */
#include "system_common.h"
#include "diag_log.h"
#include "vwss_api_types.h"
#include "vwss_api.h"
#include "vws_platform.h"
#include "vwss_sp.h"
#include "vws_mem.h"
#include "vws_json.h"
#include "vwss_diag.h"
#include "ThreadPool.h"
#include "vws_cmn_cfg.h"


/************************internal functions**********************************/
static SYSTEM_STATUS ProcessSPRequest(void *req_params);

/******************************************************************************
 *  Function Name : VWSS_SP_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  start the initialization of the Service Provider Agent
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           VWSS client is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Init(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
	VWSS_DECLARE_FN();

	VWSS_LOG_INFO(("VWSS_SP_Term yet to be implemented."));

	VWSS_LOG_FN_EXIT(status);	
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_SP_Term
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  terminate the Service Provider Agent
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           VWSS client is termination.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Term(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
	VWSS_DECLARE_FN();

	VWSS_LOG_INFO(("VWSS_SP_Term yet to be implemented."));

	VWSS_LOG_FN_EXIT(status);	
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_SP_ExecuteRequest
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to assign the job
 *                  to thread pool
 *
 *  \param[IN]      VWSS_SP_REQUEST_PARAMS
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *
 *  \pre            None.
 *
 *  \post           Post the job to thread pool.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_ExecuteRequest(VWSS_SP_REQUEST_PARAMS *in_request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_DECLARE_FN();

    if(VALIDATE_IN_PARAMS(in_request_params))
    {
        VWSS_LOG_ERROR(("SP request_params is NULL"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
#ifdef THREAD_POOL_ENABLE
    
        ThreadPoolJob job = {0};
    
        THREAD_POOL_JobInit( &job, (start_routine)ProcessSPRequest, (void *)in_request_params);
        THREAD_POOL_JobSetFreeFunction( &job, NULL );
        THREAD_POOL_JobSetPriority( &job, HIGH_PRIORITY );
    
        if (OK != THREAD_POOL_Add(THREAD_POOL_GetThreadPooldata(), &job, NULL))
        {
            VWSS_LOG_ERROR(("VWSS_SP_ExecuteRequest : ThreadPoolAdd Failed !"));
            status = VWSS_API_STATUS_ERROR;
        }
#else
        status = ProcessSPRequest((void *)in_request_params);
        
#endif /* THREAD_POOL_ENABLE */
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : ProcessSPRequest
 *****************************************************************************/
 /*!
 *  \brief          This function used to redirect the query to corresponding
 *                  service.
 *
 *  \param[IN]      SP_VWSS_REQUEST_PARAMS
 *
 *  \param[OUT]     None
 *
 *  \return         None
 *
 *  \pre            None.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/
static SYSTEM_STATUS ProcessSPRequest(void *req_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
	VWSS_DECLARE_FN();

	VWSS_LOG_INFO(("ProcessSPRequest yet to be implemented."));

	VWSS_LOG_FN_EXIT(status);
    return status;
}


