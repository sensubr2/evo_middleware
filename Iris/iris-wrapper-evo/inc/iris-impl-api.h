/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : IRIS-IMPL
*  Task/Module Name   : IRIS-IMPL API
*  File Name          : iris-impl-api.h
*  Author             :
*  Originated         :
*
*  Description        : External Interfaces provided by IRIS-SDK Wrapper
*
******************************************************************************/

#ifndef _IRIS_IMPL_API_H_
#define _IRIS_IMPL_API_H_

/**
* @addtogroup  IRIS_IMPL
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/
#include "iris-impl-types.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
Definitions
\*****************************************************************************/
/*
 * brief  This enumerates the statistics of DAI_PROBE events.
 *        CAUTION: AppEngine depends on this enum and 'DAI_SDK_DIAGNOSTICS_TYPE'
 *        having 1:1 mapping so any changes here should be updated there also.
 */
typedef enum _E_IRIS_IMPL_API_DIAGNOSTICS_TYPE
{
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_ATTRIBUTE = 0U,          /* Retrieve the Latest version of Stored Attributes Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_EXPRESSION,              /* Retrieve the Latest version of Stored Target Profile Expression Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_CAMPAIGN,                /* Retrieve the Latest version of Stored Campaigns Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_TARGET_STATS,            /* Retrieve the history of all target events*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_ASSET_STATUS,            /* Retrieve the Ad Asset status Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_RULE,                    /* Retrieve the Latest version of Stored Rule Payload Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SPLICE,                  /* Retrieve the Latest version of Stored Splice Message Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SA_SELECTION,            /* Retrieve the Stored SA selection Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_REPORTING,               /* Retrieve the Stored Reporting Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_THREADS,                 /* Retrieve the Stored DAI Components Thread Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_MPL_PROFILE,             /* Retrieve the MPL states Information */
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_THREADS_STACK_INFO,      /* Retrieve the Stored DAI Components Thread Stack Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_MEMPOOL_INFO,            /* Retrieve the Stored DAI Components Memory Pool Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_PROCFS,                  /* Retrieve the Stored System Proc Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_THREAD_EVENTS,           /* Retrieve and display Thread Events Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SESSION_STATES,          /* Retrieve and display session states such as ASM session create, destroy etc..*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_D1_INFO,                 /* Retrieve and display D1 descriptor Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_D2_INFO,                 /* Retrieve and display D2 descriptor Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SCD_STATS,               /* Retrieve and display scd stats Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_PARTIAL_ASSET_STATS,     /* Retrieve and display Partial Asset stats Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_FAILED_ASSET_STATS,      /* Retrieve and display Failed Asset stats Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_PROCESS_INFO,            /* Retrieve and display Process Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_CWT_CHANNEL_LIST,        /* Retrieve and display CWT Channel Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_CWT_WHITELIST,           /* Retrieve and display CWT Whitelist Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_IRIS_STAT,               /* Retrieve and display IRIS Stat Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_DISCOVERY,               /* Retrieve and display IRIS Stat Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_CHANNELS,                /* Retrieve and display IRIS Stat Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_PREFETCH_LIST,           /* Retrieve and display IRIS Stat Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_DECISION,                /* Retrieve and display IRIS Stat Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_NW_TRANSACTION,          /* Retrieve and display IRIS Stat Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_TRACE_INFO,              /* Retrieve and display IRIS Stat Info*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_IP_REPORTING,            /* Retrieve the Stored Reporting Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_IP_ASSET_STATUS,         /* Retrieve the Ad Asset status Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_IP_SPLICE,               /* Retrieve the Latest version of Stored Splice Message Information*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_IP_SA_SELECTION,
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_IRIS_OPMODE,             /* Retrieve operation Mode of IRIS*/
    E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_MAX_VALUE                /* Not to be used by client, It's only to validate the user input */
} E_IRIS_IMPL_API_DIAGNOSTICS_TYPE;

typedef enum _E_IRIS_IMPL_OPERATING_MODE
{
    E_IRIS_IMPL_OPERATING_MODE_NONE = 0,
    E_IRIS_IMPL_OPERATING_MODE_DTH,
    E_IRIS_IMPL_OPERATING_MODE_IP,
    E_IRIS_IMPL_OPERATING_MODE_HYBRID,
    E_IRIS_IMPL_OPERATING_MODE_LAST
}E_IRIS_IMPL_OPERATING_MODE;
/*****************************************************************************\
Functions prototypes
\*****************************************************************************/

/******************************************************************************
 *!
 *  \brief      Initialise resources needed by IRIS-IMPL and initialise
 *              IRIS-SDK.
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_API_InitSDK(void);


/******************************************************************************
 *!
 *  \brief      Activate resources needed by IRIS-IMPL and initialise
 *              IRIS-SDK.
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_ActiveSDK(void);


/******************************************************************************
 *!
 *  \brief      Shuts down IRIS-SDK and releases all resources allocated by
 *              IRIS-IMPL.
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_API_TermSDK(void);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_API_GetDiagnosticsInfo
 ****************************************************************************/
 /*!
 *  \brief          Get the Statistics/Diagnostics Information of a given probe type.
 *                  This API is defined to get the Statistics of DAI Probe Events as listed in E_IRIS_IMPL_API_STATISTICS_TYPE enumaration
 *                  Clients can use this API to get the requested DAI Probe event information.
 *                  The Statistics of each DAI Probe event will be stored in a file or Dynamic buffer.
 *                  When clients request the statistics of any type listed in E_IRIS_IMPL_API_DIAGNOSTICS_TYPE - This will check
 *                  the data is available for the given event or not.
 *                      If data is available - It will copy the diag_buffer_len bytes of data into the output buffer
 *                      If data is not available - It will copy data not available message to the buffer and returns IRIS_IMPL_API_STATUS_DATA_NOT_FOUND status.
 *
 *  \param[in]      diag_info_type  - Diagnostics info type describes the type of the data which client want to display on screen
 *  \param[in]      diag_buffer_len - Length of the Diagnostics buffer
 *  \param[in]      diag_buffer     - buffer to which the Diagnostics information is copied
 *
 *  \return         IRIS_IMPL_STATUS_OK - If action is successful
 *                  IRIS_IMPL_STATUS_INVALID_PARAM - If buffer len or info type is invalid
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_API_GetDiagnosticsInfo(
                        _in_ E_IRIS_IMPL_API_DIAGNOSTICS_TYPE diag_info_type,
                        _in_ uint32_t diag_buffer_len,
                        _out_ char *p_diag_buffer);

#ifdef __cplusplus
}
#endif

#endif /* _IRIS_IMPL_API_H_ */
