/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Data Provider PPS Query
*  Task/Module Name     : DP PPS query
*  File Name                  : dpa_json_pps.h
*  Author                      : Sourav Dutta
*  Originated                 : 12-Jan-2016
*
*  Description               : This file provides the interfaces required by the
*                                    clients to interact with the data provider for planner
*
******************************************************************************/

#ifndef _DPA_JSON_PPS_H_
#define _DPA_JSON_PPS_H_

#ifdef __cplusplus
extern  "C"
{
#endif

#include "pcdbif.h"
/*VWS include*/
#include "vws_json.h"
#include "dpp_pvr_api.h"

#define PPS_MAX_RECORD_ERROR_REASON   39
#define PPS_RECORD_ERROR_DEFAULT_REASON     "Recording failed"
#define PPS_PDL_ERROR_DEFAULT_REASON        "Download failed"

typedef struct
{
    ULONG   error_reason;     /* msg number   */
    UBYTE   *msg_text ;  /* msg text     */
}RECORD_REASON_ERROR_TEXT;


/*Table of record failure error msg */
#define RECORD_ERROR_REASON_TEXT_TABLE                                                                                   \
{                                                                                                                       \
    { E_XREC_ERR_REASON_NO_DISK,                              (UBYTE *)"Recording failed due to lack of available disk space"  },\
    { E_XREC_ERR_REASON_RECORD_NEVER_ENDED,                             (UBYTE *)"Recording failed due to power failure"},\
    { E_XREC_ERR_REASON_SYSTEM_SIGNAL_LOSS,                (UBYTE *)"Recording failed due to no signal"       },\
    { E_XREC_ERR_VOD_401_UNAUTHORIZED,                          (UBYTE *)"Recording failed due to unavailability of the channel"               },\
    { E_XREC_WARN_REASON_THERMAL_SHUTDOWN,              (UBYTE *)"Set-Top Box is overheated and will automatically shutdown"                },\
    { E_XREC_WARN_REASON_TUNE_FAILED,                        (UBYTE *)"Recording failed due to signal loss."},\
    { E_XREC_ERR_REASON_TIME_PASSED,                             (UBYTE *)"SRecording failed due to power failure"},\
    { E_XREC_ERR_REASON_RESERVED_1,                       (UBYTE *)"Recording failed" },\
    { E_XREC_ERR_REASON_RESERVED_2,                 (UBYTE *)"Recording failed"},\
    { E_XREC_ERR_REASON_PFR_FAILURE,                  (UBYTE *)"Recording failed due to power failure in the middle of recording."},\
    { E_XREC_ERR_REASON_TIMEOUT,                          (UBYTE *)"Recording failed"},\
    { E_XREC_ERR_REASON_PFR_SUCCESS,              (UBYTE *)"Recording failed due to power failure in the middle of recording."},\
    { E_XREC_ERR_UNREALIZE_FAIL,                        (UBYTE *)"Recording failed"},\
    { E_XREC_ERR_REALIZE_FAIL,                             (UBYTE *)"Recording failed"},\
    { E_XREC_ERR_SVL_FAIL,                         (UBYTE *)"Recording failed"},\
    { E_XREC_ERR_SVL_INDEX_FAIL,                          (UBYTE *)"Recording failed"  },\
    { E_XREC_ERR_REASON_PFR_SUCCESS,              (UBYTE *)"Recording failed"               },\
    { E_XREC_ERR_CURRENT_EVENT_IS_LATER,                        (UBYTE *)"Recording failed"},\
    { E_XREC_WARN_REASON_CA_NORUN,                              (UBYTE *)"Recording failed due to  conditional access error."  },\
    { E_XREC_WARN_REASON_CA_STOPPED,                             (UBYTE *)"Recording failed due to unavailability of the channel"},\
    { E_XREC_ERR_REASON_FILE_ERROR,                          (UBYTE *)"Recording failed"},\
    { E_XREC_WARN_REASON_SERVICE_FAILED,                (UBYTE *)"Recording failed due to signal loss"},\
    { E_XREC_ERR_REASON_MW_SHUTDOWN,                      (UBYTE *)"Recording failed"},\
    { E_XREC_WARN_REASON_RECORD_FAILED,                      (UBYTE *)"Recording failed"},\
    { E_XREC_WARN_REASON_PROGRAM_FAILED,                       (UBYTE *)"Recording failed"},\
    { E_XREC_WARN_REASON_STREAM_FAILED,                 (UBYTE *)"Recording failed"},\
    { E_XREC_WARN_REASON_CONFLICT_USER_REQUEST,                  (UBYTE *)"Recording stopped due to conflicts during recording"},\
    { E_XREC_WARN_REASON_RECORD_STOPPED,                          (UBYTE *)"Recording failed"},\
    { E_XREC_WARN_REASON_CA_UNKNOWN,              (UBYTE *)"Recording failed due to unavailability of the channel"},\
    { E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE,                        (UBYTE *)"Recording failed due to change in programme schedule"},\
    { E_XREC_ERR_REASON_UNSUPPORTED_STREAM_TYPE,                             (UBYTE *)"Recording failed"},\
    { E_XREC_ERR_REASON_DISK_CHECK,                         (UBYTE *)"Recording failed"},\
    { E_XREC_ERR_REASON_UNKNOWN ,                          (UBYTE *)"Recording failed"},\
    { E_XREC_WARN_REASON_UNKNOWN ,              (UBYTE *)"Recording failed"},\
    { E_XREC_WARN_REASON_WRONG_TIER_TABLE,                        (UBYTE *)"Recording failed"},\
    { E_XREC_WARN_REASON_CA_NO_PERMISSIONS,                              (UBYTE *)"Recording failed"  },\
    { E_XREC_ERR_REASON_WRONG_CONTENT_GROUP,                             (UBYTE *)"Recording failed"},\
    { E_XREC_ERR_REASON_DISAPPEARED ,                          (UBYTE *)"Recording failed due to change in programme schedule "},\
    { E_XREC_ERR_REASON_UNKNOWN ,                (UBYTE *)"Recording Failed"}\
}


/*****************************************************************************
 *  Function Name : DPA_JSON_PPS_Init
 *****************************************************************************/
 /*!
 *  \brief              Registers DP with PCDB. Initializes DP PPS.
 *
 *  \param[IN]      void
 *
 *  \param[OUT]   NA
 *
 *  \return          DP_API_STATUS_OK - Upon success,
 *                      DP_API_STATUS_ALREADY_EXIST - client is already there.
 *                      DP_API_STATUS_INTERNAL_SERVER_ERROR - faild to create PCDB client
 *
 *  \pre              PCDB should be initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_PPS_Init(void);

/*****************************************************************************
 *  Function Name : DPA_JSON_PPS_Term
 *****************************************************************************/
 /*!
 *  \brief              Unregisters DP with PCDB. Unitializes DP PPS.
 *
 *  \param[IN]      void
 *
 *  \param[OUT]   NA
 *
 *  \return          DP_API_STATUS_OK - Upon success,
 *                      DP_API_STATUS_INTERNAL_SERVER_ERROR - PCDB UnRegister Client failed.
 *
 *****************************************************************************/

SYSTEM_STATUS DPA_JSON_PPS_Term(void);

/*****************************************************************************
* Function Name  : DPA_JSON_PPSGetList()
* Description       : Gets the PPS list as a JSON response
* param[IN]        : DPA_JSON_REQUEST_PARAMS *request_params
* param[OUT]     : NA
*  \return          DP_API_STATUS_OK - Upon success,
*                      DP_API_STATUS_INVALID_PARAMETER - on worng req param
*                      DP_API_STATUS_NO_DATA - no data for located prog.
*                      DP_API_STATUS_NO_MEMORY - no memory
*                      DP_API_STATUS_INTERNAL_SERVER_ERROR - otherwise.
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_PPSGetList(DPA_JSON_REQUEST_PARAMS *request_params);


/*****************************************************************************
 *  Function Name : DP_PPS_GetLocatedProgramInfo
 *****************************************************************************/
 /*!
 *  \brief              get prog info based on prog id
 *
 *  \param[IN]      XPROGRAM_ID prog_id
 *
 *  \param[OUT]   DP_PVR_CATALOG_ITEM_DETAILS *catalog_item
 *
 *  \return          DP_API_STATUS_OK - Upon success,
 *                      DP_API_STATUS_NO_DATA - no data for located prog.
 *                      DP_API_STATUS_INVALID_PARAMETER - invalid catalog_item
 *                      DP_API_STATUS_INTERNAL_SERVER_ERROR - otherwise.
 *
 *****************************************************************************/

SYSTEM_STATUS DP_PPS_GetLocatedProgramInfo(XPROGRAM_ID prog_id, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item);

/*****************************************************************************
 *  Function Name : DP_PPS_ComposeJsonError
 *****************************************************************************/
 /*!
 *  \brief              provides json error message
 *
 *  \param[IN]      DPA_JSON_REQUEST_PARAMS *request_params,
 *                        SYSTEM_STATUS err_status, char *sub_error_code
 *
 *  \param[OUT]   internally create json response
 *
 *  \return          SYSTEM_STATUS
 *
 *****************************************************************************/

SYSTEM_STATUS DP_PPS_ComposeJsonError(DPA_JSON_REQUEST_PARAMS *request_params, SYSTEM_STATUS err_status, char *sub_error_code);


#ifdef __cplusplus
}
#endif

#endif /* _DPA_JSON_PPS_H_ */

