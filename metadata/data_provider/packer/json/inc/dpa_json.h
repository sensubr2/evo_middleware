/*****************************************************************************
*  Copyright(c) 2021  : Synamedia Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP
*  File Name           : dpa_json.h
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 13-Aug-2013
*
*  Description         : This file provides the interfaces for the
*                        clients of data provider initialization/termination
******************************************************************************/
#ifndef DPA_JSON_CLIENT_H_
#define DPA_JSON_CLIENT_H_

#include "vws_platform.h"

#ifdef ENABLE_REF_API_SUPPORT
#include "vws_json.h"
#endif

/******************************************************************************
###############################################################################
#                             Defines                                         #
###############################################################################
******************************************************************************/

#define DPA_COMP_NAME                    ("DATA_PROVIDER")

#define HTTP_REQUEST_PATH_LENGTH                (256)
#define HTTP_REQUEST_METHOD_LENGTH              (3)

#define DPA_JSON_REQUEST_PATH_SERVICE           "/cmdc/services"
#define DPA_JSON_REQUEST_PATH_SERVICE_LEN       (14)

#define DPA_JSON_REQUEST_PATH_EVENT             "/cmdc/services/schedule/"
#define DPA_JSON_REQUEST_PATH_EVENT_LEN       (24)

#define DPA_JSON_REQUEST_PATH_CONTENT           "/cmdc/content"
#define DPA_JSON_REQUEST_PATH_CONTENT_LEN       (13)

#define DPA_JSON_REQUEST_PATH_UPM               "/upm"
#define DPA_JSON_REQUEST_PATH_UPM_LEN           (4)

#define DPA_JSON_REQUEST_PATH_PPS               "/pps/households"
#define DPA_JSON_REQUEST_PATH_PPS_LEN           (15)

#define DPA_JSON_REQUEST_PATH_RECOMMEND         "/cmdc/recommend/"
#define DPA_JSON_REQUEST_PATH_RECOMMEND_LEN     (16)

#define REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH           "/service/preference/recommend"
#define REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH_LEN       29

#define DPA_JSON_REQUEST_PATH_REF_LIB               "/agg/library"
#define DPA_JSON_REQUEST_PATH_REF_LIB_LEN           (12)

#define DPA_JSON_REQUEST_PATH_REF_PLANNER           "/agg/library/planner"
#define DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN       (20)

#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES           "/userProfiles"
#define DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LEN       (13)

#define DPA_JSON_REQUEST_PATH_REF_CHANNELS           "/channels"
#define DPA_JSON_REQUEST_PATH_REF_CHANNELS_LEN      (9)

#define DPA_JSON_REQUEST_PATH_REF_CONTENT_INSTANCES     "/contentInstances"
#define DPA_JSON_REQUEST_PATH_REF_CONTENT_INSTANCES_LEN (17)

#define DPA_JSON_REQUEST_PATH_REF_GRID                  "/agg/grid"
#define DPA_JSON_REQUEST_PATH_REF_GRID_LEN              (9)

#define DPA_JSON_REQUEST_PATH_REF_AGG_CONTENT              "/agg/content"
#define DPA_JSON_REQUEST_PATH_REF_AGG_CONTENT_LEN          (12)

#define DPA_JSON_REQUEST_PATH_REF_CATEGORIES              "/categories"
#define DPA_JSON_REQUEST_PATH_REF_CATEGORIES_LEN          (11)

#ifdef ENABLE_EPG_ADS_SUPPORT
#define DPA_JSON_REQUEST_PATH_EPG_ADS              "/adZones"
#define DPA_JSON_REQUEST_PATH_EPG_ADS_LEN          (8)
#endif /*ENABLE_EPG_ADS_SUPPORT*/

#ifdef ENABLE_INFINITE_UX_SUPPORT
#define DPA_JSON_REQUEST_PATH_MHC_BOOK_INFO              "/mhc/bookingInfo"
#define DPA_JSON_REQUEST_PATH_MHC_BOOK_INFO_LEN          (16)
#define DPA_JSON_REQUEST_PATH_MW_BOOKING_INFO_LIST       "/middleware/bookingsInfoList"
#define DPA_JSON_REQUEST_PATH_MW_BOOKING_INFO_LIST_LEN   (28)
#define DPA_JSON_REQUEST_PATH_MW_CHANNELS                "/middleware/channels"
#define DPA_JSON_REQUEST_PATH_MW_CHANNELS_LEN            (20)
#define DPA_JSON_REQUEST_PATH_MW_EVENTS_INFO             "/middleware/eventInfo"
#define DPA_JSON_REQUEST_PATH_MW_EVENTS_INFO_LEN         (21)
#define DPA_JSON_REQUEST_PATH_MW_CONNECTED_LOCKED        "/middleware/connectedLockedChannels"
#define DPA_JSON_REQUEST_PATH_MW_CONNECTED_LOCKED_LEN    (35)
#endif /* ENABLE_INFINITE_UX_SUPPORT */

#define DPA_TEMP_STRING_LENGTH_8B            (8)
#define DPA_TEMP_STRING_LENGTH_16B           (16)
#define DPA_TEMP_STRING_LENGTH_32B           (32)
#define DPA_TEMP_STRING_LENGTH_64B           (64)
#define DPA_TEMP_STRING_LENGTH_128B          (128)
#define DPA_TEMP_STRING_LENGTH_256B          (256)
#define DPA_TEMP_STRING_LENGTH_512B          (512)

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
typedef enum _DPA_JSON_URI_TYPE
{
    DPA_JSON_URI_TYPE_UNDEF,
    DPA_JSON_URI_TYPE_PPS_START,
    DPA_JSON_URI_TYPE_PPS_BOOKMARK,
    DPA_JSON_URI_TYPE_PPS_END,
    DPA_JSON_URI_TYPE_LASTVAL
}DPA_JSON_URI_TYPE;

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
/*!
 *  \brief Request parameters for making the HTTP request with the Data Provider
 */
typedef struct _DPA_JSON_REQUEST_PARAMS_
{
    UBYTE               method[16];
    UBYTE               *path;          /*!< path of HTTP rest request */
    USHORT              path_length;    /*!< length of the path in the rest request */
    UBYTE               *query;         /*!< query of HTTP rest request */
    USHORT              query_length;   /*!< length of the query in the rest request */
    UBYTE               *payload;       /*!< payload of HTTP rest request */
    USHORT              payload_length; /*!< length of the payload in the rest request */
    void                *user_data;     /*!< user data passed from the application  */

    /* TODO to change to DPA_ResponseCallback */
    VWSS_API_restfulResponseCallback response_callback;
#ifdef ENABLE_REF_API_SUPPORT
    VWSS_HTTP_METHOD    method_code;    /*Http method code*/
#endif
} DPA_JSON_REQUEST_PARAMS;

/******************************************************************************
###############################################################################
#                               Defines Section.                              #
###############################################################################
******************************************************************************/

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/******************************************************************************
 *  Function Name : DPA_JSON_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the start the client
 *                  by Data provider
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Data Provider is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_Init(void);

/******************************************************************************
 *  Function Name : DPA_JSON_Term
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  termination by the Data Provider.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Data Provider is termination.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_Term(void);

/******************************************************************************
 *  Function Name : DPA_JSON_GetList
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the json response
 *                  according the given parameter.
 *
 *  \param[IN]      DPA_JSON_REQUEST_PARAMS
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetList(DPA_JSON_REQUEST_PARAMS *in_request_params);

/*ENABLE_RCE_SUPPORT*/

/******************************************************************************
 *  Function Name : DPA_JSON_FrameUri
 *****************************************************************************/
 /*!
 *  \brief          This function frames external Uri for the local resources.
 *
 *  \param[IN]      uri_type is of type DPA_JSON_URI_TYPE.
 *
 *  \param[IN]      p_content_id,pointer to content id.
 *
 *  \param[IN]      p_uri ,pointer to local Uri.
 *
 *  \param[OUT]     p_external_uri,formed external Uri
 *
 *  \param[IN_OUT]  p_external_uri_len,pointer to length of external uri buffer.
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_FrameUri (DPA_JSON_URI_TYPE uri_type, UBYTE *p_content_id, UBYTE *p_uri,
                                 UBYTE *p_external_uri, USHORT *p_external_uri_len);

/******************************************************************************
 *  Function Name : DPA_JSON_ExtractUri
 *****************************************************************************/
 /*!
 *  \brief          This function extracts local Uri of resources from its external Uri.
 *
 *  \param[IN]      uri_type is of type DPA_JSON_URI_TYPE
 *
 *  \param[IN]      p_external_uri,contains json uri.
 *
 *  \param[IN_OUT]  p_uri_len ,pointer to length of local uri buffer.
 *
 *  \param[OUT]     p_uri,local Uri of a resource.
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExtractUri (DPA_JSON_URI_TYPE uri_type, UBYTE *p_external_uri, UBYTE *p_uri, UBYTE *p_uri_len);
/*ENABLE_RCE_SUPPORT*/

/******************************************************************************
 *  Function Name : DPA_JSON_GetRefConfigParams
 *****************************************************************************/
 /*!
 *  \brief          This function used to get config params struct.
 *
 *  \param[IN]      void
 *
 *  \param[OUT]     None
 *
 *  \return         REF_DPA_CONFIG_PARAMS
 *
 *  \pre            config reading.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/
void * DPA_JSON_GetRefConfigParams(void);

/******************************************************************************
 *  Function Name : DPA_JSON_GetThreadPoolHandle
 *****************************************************************************/
 /*!
 *  \brief          This function used to get thread pool handle
 *
 *  \param[IN]      void
 *
 *  \param[OUT]     None
 *
 *  \return         uint32_t
 *
 *****************************************************************************/
uint32_t DPA_JSON_GetThreadPoolHandle(void);

#endif /* !DPA_JSON_CLIENT_H_ */

