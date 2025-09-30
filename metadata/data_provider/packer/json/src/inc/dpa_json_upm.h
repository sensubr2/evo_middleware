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
*  Project Name        : Data Provider User profile queries
*  Task/Module Name    : DP UPM
*  File Name           : dpa_json_upm.h
*  Author              : Vamsi U
*  Originated          : 16-Sep-2013
*
*  Description         : This file provides the interfaces to interact
*                        with the data base
*
******************************************************************************/
#ifndef __DPA_JSON_UPM_INCLUDED__
#define __DPA_JSON_UPM_INCLUDED__


/*! \file dpa_vwss_upm.h
 *  \brief  This file provides the interfaces to interact
 *                        with the data base
 *
 */
/******************************************************************************
###############################################################################
#                             Defines                              #
###############################################################################
******************************************************************************/
/*! \ingroup DPA_defines
 * @{
 */


typedef enum _UPM_STATUS_
{
    UPM_STATUS_OK,
    UPM_STATUS_NOT_OK,
    UPM_INVALID_FIELD,
    UPM_INVALID_HOUSE_HOLD_ID,
    UPM_INVALID_USER_PROFILE_ID,
    UPM_MANDATORY_FIELD_MISSING,
    UPM_DATA_UNAVAILABLE,
    UPM_INTERNAL_SERVER_ERROR,

    UPM_LAST_VALUE
}UPM_STATUS;

#define MIN_USER_ID  (0)
#define MAX_USER_ID (5)
#define ALL_USER_ID (0xfd)

/* JSON ERROR CODES AND MESSAGES FOR UPM */

#define JSON_ERRCODE_UPM_400_001             "UPM.400.001"
#define JSON_ERRCODE_UPM_500                 "UPM.500"

#define JSON_ERRDESC_INVALID_INPUT           "Invalid Input!"
#define JSON_ERRDESC_INVALID_PARAM           "Invalid Parameter!"
#define JSON_ERRDESC_DATA_UNAVAILABLE        "Data Unavailable!"
#define JSON_ERRDESC_INTERNAL_SERVER_ERROR   "Internal Server Error!"
#define JSON_ERRDESC_HOUSEHOLD_NOT_EXISTS    "HouseHolds does not exists!"
#define JSON_ERRDESC_USERPROFILE_NOT_EXISTS  "User Profile does not exists!"
#define JSON_ERRDESC_MANDATORY_PARAM_MISSING "Mandatory Parameter Missing!"

/* json constants */
#define UPM_HOUSEHOLDS       "households"
#define UPM_USERPROFILES     "userProfiles"
#define UPM_PREFERENCES      "preferences"

#define UPM_FAVORITECHANNELSURL "favoriteChannelsUrl"
#define UPM_FAVORITECHANNELS    "favoriteChannels"
#define UPM_LOCKEDCHANNELS      "lockedChannels"
#define UPM_WISHLISTS           "namedReplayList"

/* Service information */
#define UPM_SERVICE_TABLE_NAME  "SERVICE SERV"
#define UPM_SERV_SERVICETRIPLET "SERV.s_ServiceTriplet"
#define UPM_SERV_LCN            "SERV.s_LCN"
#define UPM_SERV_SERVICE_ID      "SERV.s_ServiceID"

/* Favorite information */
#define UPM_FAV_TABLE_NAME      "FAVORITE FAV"
#define UPM_FAV_DB_LCN          "FAV.s_LCN"
#define UPM_FAV_DB_USERID       "FAV.s_UserId"
#define UPM_FAV_DB_SEQNUM       "FAV.s_SeqNum"

#define UPM_FAV_JSON_CHANNELID            "channelId"
#define UPM_FAV_JSON_SEQUENCENUMBER       "sequenceNumber"
#define UPM_FAV_JSON_LOGICALCHANNELNUMBER "logicalChannelNumber"

#define UPM_FAV_SELECT_CHANNELID            UPM_SERV_SERVICE_ID AS UPM_FAV_JSON_CHANNELID
#define UPM_FAV_SELECT_SEQUENCENUMBER       UPM_FAV_DB_SEQNUM AS UPM_FAV_JSON_SEQUENCENUMBER
#define UPM_FAV_SELECT_LOGICALCHANNELNUMBER UPM_FAV_DB_LCN AS UPM_FAV_JSON_LOGICALCHANNELNUMBER

/* plase make sure in callback for same order */
#define UPM_FAV_SELECT_FIELDS   UPM_FAV_SELECT_CHANNELID      COMMA \
                                UPM_FAV_SELECT_SEQUENCENUMBER       COMMA \
                                UPM_FAV_SELECT_LOGICALCHANNELNUMBER

/* Blocked information */
#define UPM_LKD_TABLE_NAME      "BLOCKED BKD"
#define UPM_LKD_DB_LCN          "BKD.s_LCN"

#define UPM_LCK_JSON_CHANNELID        "channelId"
#define UPM_LCK_JSON_TIMELOCKED       "timeLocked"
#define UPM_LCK_JSON_STARTTIME        "startTime"
#define UPM_LCK_JSON_DURATION         "duration"

#define UPM_LCK_SELECT_CHANNELID  UPM_SERV_SERVICE_ID AS UPM_LCK_JSON_CHANNELID
#define UPM_LCK_SELECT_TRIPLET      UPM_SERV_SERVICETRIPLET
#define UPM_LCK_SELECT_TIMELOCKED "0" AS UPM_LCK_JSON_TIMELOCKED
#define UPM_LCK_SELECT_STARTTIME  "0" AS UPM_LCK_JSON_STARTTIME
#define UPM_LCK_SELECT_DURATION   "0" AS UPM_LCK_JSON_DURATION

#define UPM_LKD_SELECT_FIELDS   UPM_LCK_SELECT_CHANNELID  COMMA \
                                UPM_LCK_SELECT_TRIPLET COMMA \
                                UPM_LCK_SELECT_TIMELOCKED COMMA \
                                UPM_LCK_SELECT_STARTTIME  COMMA \
                                UPM_LCK_SELECT_DURATION

#define UPM_FAVORITE_QUERY_STMT "SELECT "UPM_FAV_SELECT_FIELDS" FROM \
        "UPM_FAV_TABLE_NAME" JOIN "UPM_SERVICE_TABLE_NAME" WHERE "UPM_FAV_DB_LCN" = "UPM_SERV_LCN

#define UPM_LOCKED_QUERY_STMTS "SELECT "UPM_LKD_SELECT_FIELDS" FROM \
        "UPM_LKD_TABLE_NAME"  JOIN "UPM_SERVICE_TABLE_NAME" WHERE "UPM_LKD_DB_LCN" = "UPM_SERV_LCN

#define UPM_WISHLIST_TYPE_INVALID           0
#define UPM_WISHLIST_TYPE_CONTENT_ID        1
#define UPM_WISHLIST_TYPE_FILTER_STR        2

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
/*! \ingroup DPA_enums
 * @{
 */
/*!
 *  \brief  TODO : Future Use/.
            This enumerates the various request types.
 */

typedef enum _DPA_UPM_REQUEST_TYPE_
{
    DPA_UPM_CONFIG_TYPE_INVALID         = 0, /*!< Undefined value. */

    DPA_UPM_REQUEST_TYPE_DEVICE         = 1,
    DPA_UPM_REQUEST_TYPE_USER_PROFILE   = 2,
    DPA_UPM_REQUEST_TYPE_PREFERENCES    = 3,
    DPA_UPM_REQUEST_TYPE_FAVORITES      = 4,
    DPA_UPM_REQUEST_TYPE_LOCKED         = 5,
    DPA_UPM_REQUEST_TYPE_WISHLISTS      = 6,

    DPA_UPM_REQUEST_TYPE_LAST_VALUE     = 4 /*!< Last value, undefined value. */

} DPA_UPM_REQUEST_TYPE;

/*! @} */

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
/*! \ingroup DPA_structs
 * @{
 */

typedef struct _UPM_PARAMS_
{
    USHORT user_profile_id;
    UBYTE house_hold_id[MAX_LENGTH];
    UBYTE device_id[MAX_LENGTH];
    UBYTE   preference_name[MAX_LENGTH];
}UPM_PARAMS;

/******************************************************************************
 *  Function Name : DPA_JSON_GetUPMList
 *****************************************************************************/
 /*!
 *  \brief          An interface to create a new get list request from the DP.
 *
 *  \param[IN]      request_params - the data provider request strucutre
 *                      DPA_JSON_REQUEST_PARAMS
 *
 *  \param[OUT]     response_params - DPA_RESPONSE_PARAMS
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetUPMList(DPA_JSON_REQUEST_PARAMS      *request_params);

/******************************************************************************
 *  Function Name : ExecuteQueryAndGetJSONResponse
 *****************************************************************************/
 /*!
 *  \brief          An interface to create a new get list request from the sql
 *                  Query.
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     sql_stmt - Sql Query to execute
 *
 *  \param[IN]     upm_type - request type (favorites/blocked)
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS ExecuteQueryAndGetJSONResponse(VWS_JSON_Context_t *json_resp,
                                     UBYTE *sql_stmt,
                                     DPA_UPM_REQUEST_TYPE upm_type);

/******************************************************************************
 *  Function Name : ExecuteNvRamActionAndGetJSONResponse
 *****************************************************************************/
 /*!
 *  \brief          An interface to create a new get list request from the NvRam.
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     upm_type - request type (favorites/blocked/WishList)
 *
 *
 *  \return         UPM_STATUS_OK - Upon success.
 *                  UPM_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS ExecuteNvRamActionAndGetJSONResponse(VWS_JSON_Context_t *json_resp,
                                     	DPA_UPM_REQUEST_TYPE upm_type);


#endif /* __DPA_JSON_UPM_INCLUDED__ */

