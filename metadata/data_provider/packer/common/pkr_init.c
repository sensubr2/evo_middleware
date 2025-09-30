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
*  Project Name        : Data Provider
*  Task/Module Name    : D Packer
*  File Name           : pkr_init.c
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 21-Nov-2013
*
*  Description         : This file provides the public interfaces & enums
*                           required by the internal & external clients
*                           of data provider.
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "locator.h"
#include "apisienq.h"

/* CMCF Includes */
#include "system_common.h"

/* EMD Includes */
#include "dp_api.h"
#include "db_log.h"
#include "db_client_api.h"
#include "pkn_internal.h"
#include "pkr_init.h"
#include "pkr_task.h"
#include "dpp_event_api.h"
#include "pkr_db.h"

#ifdef FEATURE_VWS_SUPPORT
#include "vwss_api.h"
#include "dpa_json.h"
#endif

/******************************************************************************
 *  Function Name : PKR_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  start the initialization of the Data Provider Agent.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Data Provider is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS PKR_Init(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("PKR_Init");
    DB_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((return_status = PKN_Init())))
    {
        DB_LOG_FATAL(("PKN_Init() failed with 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#ifndef DB_MOCK_ENABLED
    else if (!SYSTEM_STATUS_IS_OK(return_status = DP_TaskInit()))
    {
        DB_LOG_FATAL(("DP_TaskInit() failed with 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif
#ifdef FEATURE_VWS_SUPPORT
    else if (!SYSTEM_STATUS_IS_OK(return_status = DPA_JSON_Init()))
    {
        DB_LOG_FATAL(("DPA_JSON_Init() failed with 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif

#ifdef ENABLE_EMD_SUPPORT
    else if (!SYSTEM_STATUS_IS_OK(return_status = PKR_DB_Init()))
    {
        DB_LOG_FATAL(("PKR_DB_Init() failed with 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif /*ENABLE_EMD_SUPPORT  */
    else
    {
        DB_LOG_INFO1(("PKR_Init Success!!"));
    }

    DB_LOG_FN_EXIT(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : PKR_Term
 *****************************************************************************/
 /*!
 *  \brief          An interface to terminate DP interface. Once all the
 *                  interface are terminated, DP shall destroy all the
 *                  system resources.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_INITIALIZED - Is DP was not initialized.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            Data Provider is initialized.
 *
 *  \post           Data Provider is uninitialized.
 *
 *****************************************************************************/
SYSTEM_STATUS PKR_Term(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    /* TODO: Feature not supported */

    return (return_status);
}

#ifdef __cplusplus

}

#endif

