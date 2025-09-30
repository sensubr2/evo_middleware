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
*  Task/Module Name    : DP
*  File Name           : dpa_json_ref_channels.h
*  Author              :
*  Originated          :
*
*  Description         : This file provides the interfaces required
*                        to the channels module
*
******************************************************************************/

#ifndef _DPA_JSON_REF_CHANNELS_H
#define _DPA_JSON_REF_CHANNELS_H

/* Type of Channel id request type */
typedef enum _REF_CHANNEL_REQUEST_TYPE__
{
    REF_CHANNEL_REQUEST_TYPE_ALL,
    REF_CHANNEL_REQUEST_TYPE_SINGLE,
    REF_CHANNEL_REQUEST_TYPE_GRID_ALL,
} REF_CHANNEL_REQUEST_TYPE;

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/

/* Bit Mask taken from service_db_cfg.h, please sync with it in case of any change */
typedef struct system_flag_t
{
    UBYTE eit_enabled                   :1;
    UBYTE sch_available                 :1;
    UBYTE pf_available                  :1;
    UBYTE running_status                :3;
    UBYTE free_ca_mode                  :1;
    UBYTE sch_load_status               :1;
    UBYTE bat_service                   :1;
    UBYTE ip_service                    :1;
    UBYTE third_party_service           :1;
    UBYTE third_party_scan              :1;
    UBYTE third_party_stored_service    :1;
    UBYTE is_drm_protected              :1;
    UBYTE is_hidden                     :1;
    UBYTE record_ctrl                   :2;
    UBYTE catch_up_available            :1;
    UBYTE restart_available             :1;
    UBYTE eit_table1_loaded             :1;
    UBYTE eit_table2_loaded             :1;
    UBYTE replay_ctrl                   :2;
    UBYTE cdvr_available                :1;
    UBYTE is_adult                      :1;
    UBYTE store_available               :1;
    UBYTE is_playable                   :1;
    UBYTE related_recommendations_available :1;
    UBYTE reserve                       :4;
} REF_CHANNELS_SYSTEM_FLAGS;


typedef enum _DPA_JSON_REF_CHANNEL_TYPE_
{
    DPA_JSON_REF_CHANNELTYPE_UNDEF = 0,
    DPA_JSON_REF_CHANNELTYPE_SD,
    DPA_JSON_REF_CHANNELTYPE_HD,
    DPA_JSON_REF_CHANNELTYPE_3D,
    DPA_JSON_REF_CHANNELTYPE_UHD,
    DPA_JSON_REF_CHANNELTYPE_LASTVALUE,
}DPA_JSON_REF_CHANNEL_TYPE;

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/

/*REF Channels Request structure which hold info of query and path params */
/* NOTE: Please keep structure-padding in mind,
    while adding new members to the below structure */
typedef struct _REF_CHANNELS_REQUEST_PARAMS_
{
    REF_QUERY_LOCATOR_INFO query_locator_info;
    /* This is added for passing path & query params */
    DPA_JSON_REQUEST_PARAMS* url_query_params;
    REF_CHANNEL_REQUEST_TYPE req_type;
    DPA_JSON_REF_CHANNEL_TYPE ref_channel_type;
    UBYTE genre_id[DPA_TEMP_STRING_LENGTH_256B];
    UBYTE channel_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE active_user_id;
}REF_CHANNELS_REQUEST_PARAMS;


/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

SYSTEM_STATUS DPA_JSON_REF_GetChannelsList(
                                DPA_JSON_REQUEST_PARAMS *request_params);

SYSTEM_STATUS DPA_JSON_REF_ExecuteChannelsRequest(
                                REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                sqlite3_stmt *prepared_stmt,
                                VWS_JSON_Context_t *json_resp);

SYSTEM_STATUS DPA_JSON_REF_HandleChannelsRequestWithPreparedQuery(
                               REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                               VWS_JSON_Context_t *json_resp);

SYSTEM_STATUS DPA_JSON_REF_GetJsonDataForChannelsRequest(
                                    REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                    sqlite3_stmt *prepared_stmt,
                                    VWS_JSON_Context_t *json_resp);

SYSTEM_STATUS DPA_JSON_REF_BindChannelsRequestItems(
                               REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                               sqlite3_stmt *prepared_stmt);

SYSTEM_STATUS DPA_JSON_REF_GetRequestFilterChannelType( const UBYTE *param_value,
                                                USHORT param_value_len,
                                                DPA_JSON_REF_CHANNEL_TYPE *channel_type);


#endif /* _DPA_JSON_REF_CHANNELS_H */

