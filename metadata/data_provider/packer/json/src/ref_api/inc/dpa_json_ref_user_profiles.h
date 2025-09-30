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
*  Task/Module Name    :
*  File Name           :
*  Author              :
*  Originated          :
*
*  Description         : This file provides the interfaces to interact
*                        with the data base
*
******************************************************************************/
#ifndef __DPA_JSON_USER_PROFILE_INCLUDED__
#define __DPA_JSON_USER_PROFILE_INCLUDED__


/*! \file dpa_json_ref_user_profiles.h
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

/* json constants */
#define REF_USER_PROFILES     "userProfiles"
#define USER_PROFILE_SETTINGS      "settings"

#define USER_PROFILE_FAVORITECHANNELS    "favoriteChannels"
#define USER_PROFILE_LOCKEDCHANNELS      "lockedChannels"

/* Service information */
#define USER_PROFILE_SERVICE_TABLE_NAME  "SERVICE SERV"

#define USER_PROFILE_SERV_SERVICETRIPLET "SERV.s_ServiceTriplet"
#define USER_PROFILE_SERV_LCN            "SERV.s_LCN"
#define USER_PROFILE_SERV_SERVICE_ID      "SERV.s_ServiceID"

/* Favorite information */
#define USER_PROFILE_FAV_TABLE_NAME      "FAVORITE FAV"
#define USER_PROFILE_FAV_DB_LCN          "FAV.s_LCN"
#define USER_PROFILE_FAV_DB_USERID       "FAV.s_UserId"
#define USER_PROFILE_FAV_DB_SEQNUM       "FAV.s_SeqNum"

#define USER_PROFILE_FAV_JSON_CHANNELID             "id"
#define USER_PROFILE_JSON_LOGICALCHANNELNUMBER      "logicalChannelNumber"

#define USER_PROFILE_FAV_SELECT_CHANNELID            USER_PROFILE_SERV_SERVICETRIPLET AS USER_PROFILE_FAV_JSON_CHANNELID
#define USER_PROFILE_FAV_SELECT_LOGICALCHANNELNUMBER USER_PROFILE_FAV_DB_LCN AS USER_PROFILE_JSON_LOGICALCHANNELNUMBER

/* plase make sure in callback for same order */
#define USER_PROFILE_FAV_SELECT_FIELDS   USER_PROFILE_FAV_SELECT_CHANNELID      COMMA \
                                USER_PROFILE_FAV_SELECT_LOGICALCHANNELNUMBER



#define USER_PROFILE_FAVORITE_QUERY_STMT "SELECT "USER_PROFILE_FAV_SELECT_FIELDS" FROM \
        "USER_PROFILE_FAV_TABLE_NAME" JOIN " USER_PROFILE_SERVICE_TABLE_NAME" WHERE "USER_PROFILE_FAV_DB_LCN" = "USER_PROFILE_SERV_LCN

#define USER_PROFILE_BLK_JSON_CHANNELID     "channelId"
#define USER_PROFILE_BLK_JSON_TIMELOCKED     "isTimeLocked"

#define USER_PROFILE_LOCKED_SELECT_FIELDS  "SERVICE.s_ServiceTriplet AS "USER_PROFILE_BLK_JSON_CHANNELID", \
                                            BLOCKED.s_LCN AS "USER_PROFILE_JSON_LOGICALCHANNELNUMBER""

#define USER_PROFILE_LOCKED_QUERY_STMT "SELECT "USER_PROFILE_LOCKED_SELECT_FIELDS" FROM \
        BLOCKED JOIN SERVICE WHERE BLOCKED.s_LCN = SERVICE.s_LCN"

enum JSON_BLOCKED_FIELD_INDEX
{
    JSON_FIELD_BLOCKED_INDEX_TRIPLET ,
    JSON_FIELD_BLOCKED_INDEX_LCN ,
    JSON_FIELD_BLOCKED_INDEX_LAST
};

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

typedef enum _DPA_USER_PROFILES_REQUEST_TYPE_
{
    DPA_USER_PROFILES_CONFIG_TYPE_INVALID         = 0, /*!< Undefined value. */
    DPA_USER_PROFILES_REQUEST_TYPE_FAVORITES      = 1,
    DPA_USER_PROFILES_REQUEST_TYPE_LOCKED         = 2,
    DPA_USER_PROFILES_REQUEST_TYPE_LAST_VALUE     = 3 /*!< Last value, undefined value. */
} DPA_USER_PROFILES_REQUEST_TYPE;

/*! @} */

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
/*! \ingroup DPA_structs
 * @{
 */

/** VWS JSON callback Parameters */
typedef struct _REF_USER_PROF_JSON_RESPONSE_CB_
{
    VWS_JSON_Context_t* json_response;
    USHORT count;
    USHORT num_services;
} REF_USER_PROF_JSON_RESPONSE_CB;

typedef struct _USER_PROFILE_PARAMS_
{
    UBYTE user_profile_id;
    UBYTE preference_name[MAX_LENGTH];
}USER_PROFILE_PARAMS;


/******************************************************************************
 *  Function Name : DPA_JSON_GetRefUserProfiles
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
SYSTEM_STATUS DPA_JSON_GetRefUserProfiles(DPA_JSON_REQUEST_PARAMS *request_params);

/******************************************************************************
 *  Function Name : DPA_JSON_ExecuteUserProfilesQueryAndGetJSONResponse
 *****************************************************************************/
 /*!
 *  \brief          An interface to create a new get list request from the sql
 *                  Query.
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     sql_stmt - Sql Query to execute
 *
 *  \param[IN]     user_profiles_type - request type (favorites/blocked)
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
SYSTEM_STATUS DPA_JSON_ExecuteUserProfilesQueryAndGetJSONResponse(VWS_JSON_Context_t *json_resp,
                                     UBYTE *sql_stmt,
                                     DPA_USER_PROFILES_REQUEST_TYPE user_profiles_type,
                                     USHORT num_services);

#endif /* __DPA_JSON_USER_PROFILE_INCLUDED__ */

