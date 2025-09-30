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
*  Task/Module Name    : DP API
*  File Name           : dp_init.c
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 13-Aug-2013
*
*  Description         : This file provides the interfaces for initialization/
*                           termination of data provider module
*
******************************************************************************/
#ifdef __cplusplus
    extern "C" {
#endif

/* ANSI Includes */
#include <stdio.h>
#include <time.h>
#include "type.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

/* CMCF Includes */
#include "system_common.h"
#include "sqlite3.h"

/* API includes */
#include "apitype.h"

#ifdef ENABLE_INFINITE_UX_SUPPORT
#include "adaptor_bridge.h"
#endif

#ifdef ENABLE_IBSI_SUPPORT
#include "ibsi.h"
#include "db_client_api.h"
#endif


/* EMD Includes */
#include "ucos.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_service.h"
#include "db_init.h"
#include "pkr_init.h"
#include "dp_cfg.h"
#include "dp_log.h"

#ifdef ENABLE_DP_FILE_SERVER
#include "dp_file_server.h"
#endif /*ENABLE_DP_FILE_SERVER*/

#ifdef ENABLE_IBSI_SUPPORT
#define DB_STATUS_CHAR  10
#define DCTAP_CLIENT   "DCTAP"
#endif

uint16_t               g_dp_unique_handle_count = 0;
DP_CONFIGURATIONS      g_dp_configurations = {INVALID_BOUQUET_ID, TRUE, {0}, 0};

/* Global Diag log ID */
DIAG_LOG_uiSegmentId_t g_dp_logging_id;

/* DB OnDemand initalisation */
extern  SYSTEM_STATUS DBO_Init(void);


/******************************************************************************
 *  Function Name : DP_API_Init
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
SYSTEM_STATUS DP_API_Init(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;

    DP_DECLARE_FUNCTION("DP_API_Init");
    DP_LOG_FN_ENTRY();

#if (defined(ENABLE_IBSI_SUPPORT) || defined (ENABLE_EXTENDED_MHSI_SUPPORT)) && defined(ENABLE_INFINITE_UX_SUPPORT)
    Adaptor_bridge_init();
#endif

#ifdef ENABLE_EMD_SUPPORT

    if (!SYSTEM_STATUS_IS_OK((return_status = DP_MemInit())))
    {
        printf("\n DP_MemInit() failed with 0x%08X\n", return_status);

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_Init())))
    {
        printf("\nDIAG_LOG_Init() failed with 0x%08X\n", return_status);

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)DP_COMP_NAME,
                                            (uint32_t)strlen((const char*)DP_COMP_NAME),
                                            NULL,
                                            &g_dp_logging_id))))
    {
        printf("\nDIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X\n",
            DP_COMP_NAME, return_status);

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK((return_status = DP_CFG_InitConfigValues())))
    {
        DP_LOG_FATAL(("DP_CFG_InitConfigValues() failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
#ifdef ENABLE_FEATURE_ENC
    else if(!SYSTEM_STATUS_IS_OK((return_status = DP_CFG_InitEncConfigValues())))
    {
        DP_LOG_FATAL(("DP_CFG_InitEncDbConfigValues() failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
#endif
    else if (SQLITE_OK != (sqlite_status = sqlite3_enable_shared_cache(TRUE)))
    {
        /*
         * Can't use diag here, as diag init might have failed.
         * THIS ERROR IS NEVER EXPECTED.
         */
        DP_LOG_FATAL(("sqlite3_enable_shared_cache(TRUE) failed with status: 0x%08X", sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = DB_Init()))
    {
        /*
         * Can't use diag here, as diag init might have failed.
         * THIS ERROR IS NEVER EXPECTED.
         */
        DP_LOG_FATAL(("DB_Init() failed with status: 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = DBO_Init()))
    {
        /*
         * Can't use diag here, as diag init might have failed.
         * THIS ERROR IS NEVER EXPECTED.
         */
        DP_LOG_FATAL(("DBO_Init() failed with status: 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
#endif /* End of ENABLE_EMD_SUPPORT*/
    if (!SYSTEM_STATUS_IS_OK(return_status = PKR_Init()))
    {
        /*
         * Can't use diag here, as diag init might have failed.
         * THIS ERROR IS NEVER EXPECTED.
         */
        DP_LOG_FATAL(("PKR_Init() failed with status: 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
#ifdef ENABLE_DP_FILE_SERVER
        return_status = DP_StartFileServer();
        if (!SYSTEM_STATUS_IS_OK(return_status))
        {
            DP_LOG_ERROR(("DP_StartFileServer() failed with status: 0x%08X", return_status));
        }
#endif /*ENABLE_DP_FILE_SERVER*/

        return_status = DP_API_STATUS_OK;
    }

    return (return_status);
}

/******************************************************************************
 *  Function Name : DP_API_Term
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
SYSTEM_STATUS DP_API_Term(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

#if (defined(ENABLE_IBSI_SUPPORT) || defined (ENABLE_EXTENDED_MHSI_SUPPORT)) && defined(ENABLE_INFINITE_UX_SUPPORT)
    Adaptor_bridge_term();
#endif
    if (!SYSTEM_STATUS_IS_OK(return_status = PKR_Term()))
    {
        /*
         * Can't use diag here, as diag init might have failed.
         * THIS ERROR IS NEVER EXPECTED.
         */
        DP_LOG_FATAL(("PKR_Term() failed with status: 0x%08X\n", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

#ifdef ENABLE_EMD_SUPPORT
    else if (!SYSTEM_STATUS_IS_OK(return_status = DB_Term()))
    {
        /*
         * Can't use diag here, as diag init might have failed.
         * THIS ERROR IS NEVER EXPECTED.
         */
        DP_LOG_FATAL(("DB_Term() failed with status: 0x%08X\n", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif /* ENABLE_EMD_SUPPORT */
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    return (return_status);
}


/******************************************************************************
 *  Function Name : DP_API_GetDatabaseName
 *****************************************************************************/
 /*!
 *  \brief          An interface to return the database name for the specified database type
 *
 *  \param[IN]           database_type ==> service/event
 *
 *  \param[OUT]         database_name           ==> database name
 * \param[IN_OUT]     database_name_length ==> database name length
 *
 *  \return      DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/

SYSTEM_STATUS DP_API_GetDatabaseName(DP_API_DATA_TYPE database_type,
                                             uint8_t  *database_name,
                                             uint32_t *database_name_length)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    uint32_t name_length = 0;

    DP_DECLARE_FUNCTION("DP_API_GetDatabaseName");
    if ((database_name == NULL) || (database_name_length == NULL) )
    {
        return (status);
    }

    switch(database_type)
    {
        case DP_API_DATA_TYPE_SERVICE:
            name_length = snprintf((char *)database_name, *database_name_length, "%s%s%s", DP_DB_FOLDER_PATH, DP_SERVICE_DB_NAME, DP_DB_EXTENSION);
            status = DP_API_STATUS_OK;
        break;
        default:
        break;
    }

    if(name_length >= *database_name_length)
    {
         DP_LOG_FATAL(("DP_API_GetDatabaseName()::buffer length is not sufficent::Buffer length = [%d]\n", *database_name_length));
         *database_name_length = 0;
          status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        DP_LOG_INFO1(("DP_API_GetDatabaseName() database_name[%s]", database_name));
    }
    return (status);
}


SYSTEM_STATUS DP_API_SetConfigParams(DP_API_CONFIG_PARAMS config_params,
                                     void *value)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    switch (config_params)
    {
        case DP_API_CONFIG_PARAMS_BOUQUET_ID:
            g_dp_configurations.bouquet_id = *((uint16_t *)value);
#ifdef ENABLE_EMD_SUPPORT
            DBS_BAT_ResetBatVersionNumber();
#endif /* ENABLE_EMD_SUPPORT */
            return_status = DP_API_STATUS_OK;
            break;

       case DP_API_CONFIG_PARAMS_PROCESS_NEW_TABLE:
            g_dp_configurations.process_new_table = *((bool *)value);
            return_status = DP_API_STATUS_OK;
            break;

       case DP_API_CONFIG_PARAMS_NW_SCAN:
            g_dp_configurations.network_scan = *((DP_API_NETWORK_CONFIG *)value);
            return_status = DP_API_STATUS_OK;
            break;

        case DP_API_CONFIG_PARAMS_SI_LANGUAGE:
            g_dp_configurations.si_language = *((ISO639 *)value);
            return_status = DP_API_STATUS_OK;
            break;

        default:
            return_status = DP_API_STATUS_NOT_OK;
            break;
    }

    return (return_status);
}


/******************************************************************************
 *  Function Name : DP_API_GetConfigParams
 *****************************************************************************/
 /*!
 *  \brief          An interface to retrieve the config params value
 *                  which is set in the stack. Some values are read from project specific cfg
 *                  and some are from the other interfaces. Currently this function being used only for string format
 *                  To be expanded in future as required
 *
 *  \param[IN]      DP_API_CONFIG_PARAMS - the parameter value for which the call is made
 *
 *  \param[OUT]     value - the value that is set for given parameter
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            Data Provider is initialized.
 *
 *  \post           Data Provider is uninitialized.
 *
 *****************************************************************************/
SYSTEM_STATUS DP_API_GetConfigParams(DP_API_CONFIG_PARAMS config_params,
                                         void *value)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    switch (config_params)
    {
        case DP_API_CONFIG_PARAMS_STRING_FORMAT:
            *((DP_API_STRING_FORMAT*)value) = g_dp_configurations.db_string_format;
            return_status = DP_API_STATUS_OK;
            break;

        case DP_API_CONFIG_PARAMS_SI_LANGUAGE:
            *((ISO639 *)value) = g_dp_configurations.si_language;
            return_status = DP_API_STATUS_OK;
            break;

        default:
            /*Currently the function is required to handle only STRING format. To be extended in future as required */
            DP_LOG_FATAL(("DP_API_GetConfigParams - failed "));
            break;
    }
    return (return_status);
}


uint32_t DP_API_GetMilliSeconds()
{
    uint32_t    milli_seconds = 0;
    ULONG    ul_secs, ul_nsecs;
    int32_t     retval;

#ifdef DB_MOCK_ENABLED

#else /* !DB_MOCK_ENABLED */
    retval = OS_GetClockTime(&ul_secs, &ul_nsecs);
    if (retval != -1)
    {
         milli_seconds  = ul_secs * 1000;
         milli_seconds += (ul_nsecs / 1000000);
    }
    else
    {
        DP_LOG_ERROR(("OS_GetClockTime() failed with errno = %d \n", retval));
    }
#endif /* DB_MOCK_ENABLED */

    return (milli_seconds);
}

#ifdef __cplusplus

}

#endif
