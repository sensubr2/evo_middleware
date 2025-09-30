/*****************************************************************************
*  Copyright (c) 2019       : Synamedia
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cloud sync
*  Task/Module Name    : sek Update sync
*  File Name           : sek_update.h
*  Author                : Kunal Kishor
*  Originated          : 29th Dec 2019
*
******************************************************************************/

#ifndef _SEK_UPDATE_H_
#define _SEK_UPDATE_H_

#define REF_API_JSON_FIELD_CHANNELS "channels"
#define REF_API_JSON_FIELD_LCN "logicalChannelNumber"
#define REF_API_JSON_FIELD_SEK "id"
#define REF_API_JSON_FIELD_TOTAL "total"
#define REF_API_JSON_FIELD_COUNT "count"
#define REF_API_JSON_FIELD_MEDIA "media"
#define REF_API_JSON_FIELD_TYPE "type"
#define REF_API_JSON_FIELD_MIME_TYPE "mimeType"
#define REF_API_JSON_FIELD_URL "url"
#define REF_API_JSON_FIELD_HEIGHT "height"
#define REF_API_JSON_FIELD_WIDTH "width"
#define REF_API_JSON_FIELD_SERVICE_NAME "name"
#define REF_API_JSON_FIELD_APP_ID "appId"
#define REF_API_JSON_FIELD_CLIENT_TOKEN "clientToken"

#define DB_MEDIA_FIELD "{\"mimeType\": \"image/svg+xml\",\"height\": 70,\"width\": 70,\"adult\": false,\"uri\": \"%s\""
#define DB_MEDIA_TYPE_INV_FIELD ",\"type\": \"inverted\"},"
#define DB_MEDIA_TYPE_REG_FIELD ",\"type\": \"regular\"}]"

#define SEK_UPDATE_APP_INFO_JSON ("{\"uri\":\"appid:%s\"}")

/* This needs to be in sync with SP_REF_SERVICE_LIST_UPDATE_PARAMS as its sent as event payload*/
typedef struct CLSYNC_SERVICE_LIST_UPDATE_PARAMS_
{
    /*If profile type param not sent with request, then use existing profile type itself */
    BOOLEAN use_existing_profile_type;
    BOOLEAN is_adults_profile;
}CLSYNC_SERVICE_LIST_UPDATE_PARAMS;

typedef void (*SEKUpdateStatusCallback)(SEK_UPDATE_STATUS status, SEK_UPDATE_EVENT_TYPE update_type);

/**  @brief Initialize SEK Update plugin/module.
  *  @param[in] void:
  *  Register conn status  handler with cloud sync.
  */
SYSTEM_STATUS SEK_UPDATE_Init(void);

/**  @brief Register callback for SEK update notifications.
  *  @param[in] handler:
  *  @param[in] update_type:update_type client is interested in. multiple events can be ORed if client interested in multiple events.
  */
SYSTEM_STATUS SEK_UPDATE_RegisterUpdateStatusHandler(SEK_UPDATE_EVENT_TYPE update_type, SEKUpdateStatusCallback handler);

/**  @brief Trigger ServiceList Update
  *  @param[in] void:
  *  Trigger ServiceList Update based on the request from EPG.
  */
SYSTEM_STATUS SEK_UPDATE_TriggerServiceListUpdate(CLSYNC_SERVICE_LIST_UPDATE_PARAMS svc_list_update_params);

/**  @brief Gets ClientToken needed for shared API request.
  *  @param[out] *client_token_buffer: client token data
  *  sample output: "v:1!r:81000!ur:POSTPAID!community:SYNAMEDIA!t:k!dt:STB-4K!f:byoux!pd:byoux!pt:Kids"
  *  @param[in/out] *buffer_size: input buffer size, output length of clientToken
  *  Retrieve clientToken required to make shared API requests.
  *  Returns SYSTEM_STATUS_OK - when clientToken data is retrieved success
  *  Returns SYSTEM_STATUS_NOT_OK - when clientToken not available.
  */
SYSTEM_STATUS SEK_UPDATE_GetClientToken(char *client_token_buffer, USHORT *buffer_size);

#endif
