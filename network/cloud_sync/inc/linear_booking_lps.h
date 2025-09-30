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
*  Project Name        : CLOUD sync
*  Task/Module Name    : Cloud Sync
*  File Name           : linear_booking_lps.h
*  Author              : Megha G
*  Originated          : 16th dec 2018
*
*  Description         : This file provides the interfaces required to update the
*                   changes in local booking to cloud
******************************************************************************/

#ifndef LINEAR_BOOKING_LPS_H_
#define LINEAR_BOOKING_LPS_H_

/*32 bytes for the md5 string length when converted from 16byte integer and 1 for NULL character*/
#define LINEAR_BOOKING_MD5DIGEST_LEN    33

#define IS_HTTP_REQUEST_SUCCESS(http_code)  ((http_code < HTTP_STATUS_CODE_400)||(HTTP_STATUS_CODE_510 == http_code))
#define IS_HTTP_RETRIABLE_ERROR(http_code)  ((http_code == HTTP_STATUS_CODE_500)||(http_code == HTTP_STATUS_CODE_502)||(http_code == HTTP_STATUS_CODE_503))

#define IS_SYNC_FLAG_SET(sync_flag, value)  (sync_flag & value)

#define LPS_ASYNC_BOOKING_PREFIX    "lps/v1/async/dthBookings/"

typedef enum LINEAR_BOOKING_LPS_REQ_TYPE_
{
    LINEAR_BOOKING_LPS_REQ_TYPE_NONE,
    LINEAR_BOOKING_LPS_REQ_TYPE_ADD,
    LINEAR_BOOKING_LPS_REQ_TYPE_DELETE,
    LINEAR_BOOKING_LPS_REQ_TYPE_BULK_UPDATE,
    LINEAR_BOOKING_LPS_REQ_TYPE_LAST
}LINEAR_BOOKING_LPS_REQ_TYPE;

typedef enum _LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP
{
    LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET = 0,
    LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET = 1,
}LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP;


/* Database entry can have LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING flag, which means,
 * that particular entry is to be synced with cloud. we have strategy that,
 *
 * case 1
 * ======
 * pick few entries from database and make sync call with LPS to sync .
 *              In this case, LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_IN_PROGRESS will be set for those entries
 * case 2
 * ======
 * pick few entries from database and make async call with LPS to sync .
 *              In this case, LINEAR_BOOKING_LOCAL_PLANNER_ASYNC_TO_CLOUD_IN_PROGRESS will be set for those entries
 */
typedef enum _LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAG_BITS
{
   LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_UNDEF = 0x0000,
   LINEAR_BOOKING_LOCAL_PLANNER_SYNC_ANYTIME_DONE   = 0x0001,/*!< Sync is already done with LPS */
   LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING = 0x0002,/*!< syncing is to be done */
   LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_IN_PROGRESS = 0x0004,/*!< syncing is in progress */
   LINEAR_BOOKING_LOCAL_PLANNER_ASYNC_TO_CLOUD_IN_PROGRESS = 0x0008,/*!< asyncing is in progress */
   LINEAR_BOOKING_LOCAL_PLANNER_DELETE_PENDING = 0x0010, /*delete pending*/
   LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED = 0x0020, /*background updates can be honoured*/
   LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_LASTVALUE = 0xffff
}LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAG_BITS;


typedef enum _LINEAR_BOOKING_IDENTIFIER_TYPE
{
    LINEAR_BOOKING_IDENTIFIER_TYPE_INVALID =0,
    LINEAR_BOOKING_IDENTIFIER_TYPE_PROGRAM_ID =1,
    LINEAR_BOOKING_IDENTIFIER_TYPE_SIGNUP_ID =2,
    LINEAR_BOOKING_IDENTIFIER_TYPE_SERIES_ID =3,
    LINEAR_BOOKING_IDENTIFIER_TYPE_SHOW_ID =4
}LINEAR_BOOKING_IDENTIFIER_TYPE;

typedef struct _LINEAR_BOOKING_UPDATE_SYNC_FLAGS
{
    LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP operation;
    LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAG_BITS bitmask;
}LINEAR_BOOKING_UPDATE_SYNC_FLAGS;


typedef enum _LINEAR_BOOKING_STATE
{
    LINEAR_BOOKING_STATE_NONE = 0,
    LINEAR_BOOKING_STATE_RECORDED = 1,
    LINEAR_BOOKING_STATE_RECORDING = 2,
    LINEAR_BOOKING_STATE_BOOKED = 4,
    LINEAR_BOOKING_STATE_FAILED = 8,
}LINEAR_BOOKING_STATE;

typedef enum _LINEAR_BOOKING_BGUPDATE_CONTROL
{
    LINEAR_BOOKING_BGUPDATE_CONTROL_OFF = 0,
    LINEAR_BOOKING_BGUPDATE_CONTROL_ON = 1
}LINEAR_BOOKING_BGUPDATE_CONTROL;

typedef union _LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_EXTRAINFO
{
    LINEAR_BOOKING_STATE state_bitmask;
}LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_EXTRAINFO;

typedef struct _LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_INFO
{
    LINEAR_BOOKING_BGUPDATE_CONTROL control;
    LINEAR_BOOKING_IDENTIFIER_TYPE id_type;
    ULONG id_value;
    LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_EXTRAINFO extra_info;
}LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_INFO;


typedef struct _LINEAR_BOOKING_DB_PROPS_VALUES
{
    ULONG prog_id;
    ULONG event_start_time;
    ULONG event_duration;
    ULONG booking_status;
    ULONG booking_type;
    ULONG content_status;
    ULONG rec_reason;
    uint8_t service_key[CLOUDSYNC_STRING_LENGTH_32B];
    ULONG rec_start_time;
    ULONG rec_duration;
    ULONG signup_hdl;
}LINEAR_BOOKING_DB_PROPS_VALUES;


typedef enum _LINEAR_BOOKING_UPDATE_PROP_TYPE_
{
    LINEAR_BOOKING_UPDATE_PROP_TYPE_NONE,
    LINEAR_BOOKING_UPDATE_PROP_TYPE_SHOW_ID,
    LINEAR_BOOKING_UPDATE_PROP_TYPE_LAST
} LINEAR_BOOKING_UPDATE_PROP_TYPE;

typedef struct _LINEAR_BOOKING_LPS_RESPONSE_INFO_
{
    uint8_t show_id[CLOUDSYNC_STRING_LENGTH_64B];
}LINEAR_BOOKING_LPS_RESPONSE_INFO;

typedef struct _LINEAR_BOOKING_LPS_ASYNC_RESPONSE_INFO_
{
    uint32_t time_to_sync_complete;
} LINEAR_BOOKING_LPS_ASYNC_RESPONSE_INFO;

/**  @brief This function realizes the sync of local planner entry to cloud depending
  *         on the params provided;
  *  @param[in] pl : payload that contains the informaiton of content identifier whose entry needs to
  *                 be synced to cloud.
  *             ctx: system util context to be used for allocation purposes.
  *             shadow_flag: flag will tell whether BOOKING needs to be synced with PPS or not
  *             create_recurrence_flag : flag tells, whehter to create recurrence or not for cloud. This will be used incase of series
  *  @retval SYSTEM_STATUS_OK - Upon success.
  *  @retval SYSTEM_STATUS_NOT_OK - Otherwise.
  *  This takes care of conversion to LPS understandable format
  */
SYSTEMUTIL_JSON_Item LINEAR_BOOKING_LPS_FormRequest(
                        LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx, bool shadow_flag, bool create_recurrence_flag);

/**  @brief This function returns the path of LPS microservice for any sync calls to be executed
  *  @param[in] content_identifier : content id for which LPS sync is to be performed
  *             path: the string where the path is to be copied
  *             path_size: the size of the input string provided
  *  @param[out] path - The formulated path is copied onto the path argument provided.
  *  @retvalSYSTEM_STATUS_OK  - Success
  *         SYSTEM_STATUS_NOT_OK - Otherwise.
  *  This takes care of forming the path on which the LPS sync call should be exeuted for a given content identifier
  */
SYSTEM_STATUS LINEAR_BOOKING_LPS_GetSyncPath(ULONG prog_id, uint8_t* path, uint32_t path_size);

/**  @brief This function updates the sync flags in planner Database for the passed identifier
  *  @param[in] prog_id : id for which sync flags have to be updated
  *             flags: flags to be updated in sync flags alongwith the kind of update(set or unset)
  *             num_bits: number of flags to be updated
  *  @param[out] sync_flags - the updated sync_flags value
  *  @retval: None
  *  Updates the DB with the provided sync flags value for the provided identifier.
  */
LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAG_BITS LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(ULONG prog_id,
        LINEAR_BOOKING_UPDATE_SYNC_FLAGS* flags, USHORT num_bits);



 /**  @brief This is an interface function to perform sync operation on the individual or group content identifier
  *  @param[in] content_identifier: either PVR or GROUP
  *             content_identifier_len: length of the identifier passed
  *  @param[out] None -
  *  @retval: None
  *  Does one sync operation with LPS on the provided content identifier.
  */
 void LINEAR_BOOKING_PerformBackgroundSync(LINEAR_BOOKING_IDENTIFIER_TYPE identifier_type, ULONG identifier);




/**  @brief This function provides an interface to update the MD5 Digest value in Planner DB for the porvided program identifier
 *  @param[in] prog_id: Prog ID for which MD5 to be updated
 *             md5Digest: Digest value to update the planner with
 *              digestLen: Length of the digest.
 *  @param[out] SYSTEM_STATUS -
 *  @retval: None
 * Sets the LPS successfully synced MD5Digest value
 */
SYSTEM_STATUS LINEAR_BOOKING_SetLocalPlannerSyncMD5(ULONG prog_id,
                                       unsigned char* md5_digest, uint8_t digest_len);




/**  @brief This function provides an interface to fetch the database entry and fill the properties structure for
*           the provided content identifier.
 *  @param[in] content_identifier:PVR contetn identifier is expected
 *             db_props: structure to populate the result with.
 *  @param[out] SYSTEM_STATUS -
 *  @retval: None
 * Fetches the database entry for the given identifier and populats the result/
 */
SYSTEM_STATUS LINEAR_BOOKING_FetchDatabaseEntry(ULONG program_id, LINEAR_BOOKING_DB_PROPS_VALUES* db_props);



/**  @brief This function provides an interface to calculate MD5 on the passed payload.
 *  @param[in] db_props: the properties values on which MD5 needs to be calculated
 *  @param[out] md5Digest: Calculated MD5
 *  @retval: SYSTEM_STATUS
 * Runs MD5Digest algorithm on the provided input values.
 */
SYSTEM_STATUS LINEAR_BOOKING_CalculateMD5(LINEAR_BOOKING_DB_PROPS_VALUES* db_props,
                                       char* md5_digest);



/**  @brief This function updates the pData based on respective property in planner Database
  *  @param[in] prog_id : id for which sync flags have to be updated
  *             pData: the value of the data to be updated
  *             update_type: which property to be updated
  *  @retval SYSTEM_STATUS_OK - Upon success.
  *          SYSTEM_STATUS_NOT_OK - Otherwise.
  *  Updates the DB with the provided pData based on property type.
  */
SYSTEM_STATUS LINEAR_BOOKING_UpdateProperty(ULONG program_id, void *pData, LINEAR_BOOKING_UPDATE_PROP_TYPE update_type);

/**  @brief This function parse the LPS response and update the show id into lps_resp_data
  *  @param[in] http_response_buffer : response buffer received from LPS
  *             ctx: system util context to be used for allocation purposes
  *             update_type: which property to be updated
  *  @param[out] lps_resp_data - parse the LPS response and update the required field into this structure
  *  @retval SYSTEM_STATUS_OK - Upon success.
  *          SYSTEM_STATUS_NOT_OK - Otherwise.
  */
SYSTEM_STATUS LINEAR_BOOKING_ParseLPSBookingResponse(
                                    uint8_t *http_response_buffer,
                                    SYSTEMUTIL_CTX_Context sysutil_ctx,
                                    LINEAR_BOOKING_LPS_RESPONSE_INFO* lps_resp_data);


/**  @brief This function provides an interface to set the sync flags bit for the provided program.
  *  @param[in] prog_id: program ID
  *             sync_flags_bit: The bit to be set in sync flag
  *  @param[out] None
  *  @retval : value of sync flags present in Db and updated.
  */
LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAG_BITS LINEAR_BOOKING_UpdateLocalSignupSyncFlagsBit(ULONG signup_id,
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS* flags, USHORT num_bits);

/**  @brief This function provides an interface to create bulk delete payload for planner & series.
  *  @param[in] planner_pgm_list: list of program IDs
  *  @param[in] del_pgm_count: no of program IDs present in planner_pgm_list
  *  @param[in] signup_list: list of signups
  *  @param[in] planner_pgm_list: no of signup present in signup_list
  *  @param[out] None
  *  @retval : json payload which contains programs and signup
  */
SYSTEMUTIL_JSON_Item LINEAR_BOOKING_LPS_CreateBulkDeletePayload(
                                            DP_PVR_PLANNER_DELETE_TABLE_PROPS *planner_pgm_list,
                                            ULONG del_pgm_count,
                                            DP_PVR_SIGNUP_DELETE_TABLE_PROPS *signup_list,
                                            ULONG del_signup_count);

/**  @brief This function parse the LPS response as part of bulk delete/booking request and update the estimated time into lps_resp_data
  *  @param[in] http_response_buffer : response buffer received from LPS
  *             ctx: system util context to be used for allocation purposes
  *             update_type: which property to be updated
  *  @param[out] lps_resp_data - parse the LPS response and update the required field into this structure
  *  @retval SYSTEM_STATUS_OK - Upon success.
  *          SYSTEM_STATUS_NOT_OK - Otherwise.
  */
SYSTEM_STATUS LINEAR_BOOKING_ParseAsyncBookingResponse(
                                            uint8_t *http_response_buffer,
                                            SYSTEMUTIL_CTX_Context sysutil_ctx,
                                            LINEAR_BOOKING_LPS_ASYNC_RESPONSE_INFO* lps_resp_data);

SYSTEMUTIL_JSON_Item LINEAR_BOOKING_GetBookingPayloadObject(ULONG prog_id);

SYSTEMUTIL_JSON_Item LINEAR_BOOKING_CreateBulkAsyncBookingPayload(
                                            DP_PVR_PLANNER_DELETE_TABLE_PROPS *planner_pgm_list,
                                            ULONG pgm_list_count);

#endif /* !LINEAR_BOOKING_LPS_H_ */

