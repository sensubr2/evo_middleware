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
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL-DATA
*  File Name           : iris-data-impl-serv-mgr.h
*  Author              : Karthikeyan
*  Originated          :
*
*
******************************************************************************/

#ifndef IRIS_DATA_IMPL_SERV_MGR_H_
#define IRIS_DATA_IMPL_SERV_MGR_H_

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */

/* Internal interfaces being implemented by this file */

/* Internal dependencies */
#include "iris-data-impl-itc-event.h"

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
#define IRIS_DATA_SERV_STOP_REASON_USER_ABORTED     "userAbort"
#define IRIS_DATA_SERV_STOP_REASON_SERVICE_REMOVED  "serviceRmvd"
#define IRIS_DATA_SERV_STOP_REASON_SIGNAL_LOSS      "signalLoss"


/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/******************************************************************************
 *  Function Name : Iris_Mpl_DataSCDHandler
 *****************************************************************************/
 /*!
 *  \brief         Handles all simple method scd notifications
 *
 *
 *  \return
 *
 *****************************************************************************/
void Iris_Mpl_DataSCDHandler(IRIS_PES_THREAD_EVENT_PAYLOAD *payload,int32_t *p_poll_timeout);

/******************************************************************************
 *  Function Name : Iris_Mpl_DataRunLevelHandler
 *****************************************************************************/
 /*!
 *  \brief         Handles all run level notifications for pes collector
 *
 *
 *  \return
 *
 *****************************************************************************/
IRIS_IMPL_STATUS Iris_Mpl_DataRunLevelHandler(IRIS_PES_THREAD_EVENT_PAYLOAD *payload);

/******************************************************************************
 *  Function Name : IRIS_DATA_IMPL_SERV_MGR_Enable                            *
 ******************************************************************************/
 /*!
 *  \brief          Calling this function enables system to try and run SCD
 *                  XCONNECTION to IRIS Data Service whenever possible.
 *
 *  \param          void
 *
 *  \return         IRIS_IMPL_STATUS_OK if successful
 *                  IRIS_IMPL_STATUS_INVALID_PARAM if any of param not valid
 *                  IRIS_IMPL_STATUS_FAILED for any errors
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_DATA_IMPL_SERV_MGR_Enable(void);

/******************************************************************************
 *  Function Name : IRIS_DATA_IMPL_SERV_MGR_Disable                           *
 ******************************************************************************/
 /*!
 *  \brief          This function is to disable given service context type
 *
 *  \param          void
 *
 *  \return         IRIS_IMPL_STATUS_OK if successful
 *                  IRIS_IMPL_STATUS_FAILED/IRIS_IMPL_STATUS_INVALID_PARAM for any errors
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_DATA_IMPL_SERV_MGR_Disable(void);

/******************************************************************************
 *  Function Name : IRIS_DATA_IMPL_SERV_MGR_HandleServiceError                *
 ******************************************************************************/
 /*!
 *  \brief          This function lets client to notify any issues with service
 *                  detected by client such as SCD PID not present or no SCD data
 *                  received.
 *                  The service will be added to recently failed list and system
 *                  will try SCD services currently available to tune.
 *
 *  \param[in]      mpl_service_tag - tag uniquely identifying the XCONN
 *
 *  \return         IRIS_IMPL_STATUS_OK if successful
 *                  IRIS_IMPL_STATUS_FAILED for any errors
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_DATA_IMPL_SERV_MGR_HandleServiceError(
                                                IRIS_MPL_TAG mpl_service_tag);


#ifdef __cplusplus
-}
#endif
#endif /*IRIS_DATA_IMPL_SERV_MGR_H_*/

