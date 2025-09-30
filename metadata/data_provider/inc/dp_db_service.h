/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution Metadata Program
*  Task/Module Name    : Data provider
*  File Name           : dp_db_service.h
*  Author              : D.G.Patel
*  Creation Date       :
*
*  Description         : Common data types, prototypes, enums, structs for DB
*
******************************************************************************/
#ifndef _DP_DB_SERVICE_H_
#define _DP_DB_SERVICE_H_

#include "dp_common.h"

/* Service DB constants */
#define DP_SERVICE_DB_NAME          "db_service"
#define DP_SERVICE_TABLE_NAME       "service_table"

#define DP_EV_SERVICE_BASE     (0x00045000UL)
#define DP_DB_FILE_NAME_LENGTH  (32)
#define DP_DB_FILE_PATH_LENGTH  (128)

#define DP_EV_RMD_SERVICE_LOGO_DB_UPDATED DP_EV_SERVICE_BASE + 0x01
#define DP_EV_CLSYNC_SEK_UPDATE           DP_EV_SERVICE_BASE + 0x02
#define DP_EV_STATISTICS_UPDATE_TIMER       DP_EV_SERVICE_BASE + 0x03
#define DP_EV_CLSYNC_CHANNEL_LIST_UPDATE    DP_EV_SERVICE_BASE + 0x04


typedef enum _SEK_UPDATE_STATUS_
{
    SEK_UPDATE_STATUS_SUCCESS = 0,
    SEK_UPDATE_STATUS_FAILURE,
    SEK_UPDATE_STATUS_PARTIAL_SUCCESS,
    SEK_UPDATE_STATUS_SQLITE_ERROR,
    SEK_UPDATE_STATUS_LAST
}SEK_UPDATE_STATUS;

typedef void (*SEK_UPDATE_DONE_CLBK)(SEK_UPDATE_STATUS status, TAG user_data);

typedef struct _DP_PL_RMD_SERVICE_LOGO_DB_UPDATED_
{
    char db_file_path[DP_DB_FILE_PATH_LENGTH];
    char db_file_name[DP_DB_FILE_NAME_LENGTH];
} DP_PL_RMD_SERVICE_LOGO_DB_UPDATED;

typedef enum _SEK_UPDATE_EVENT_TYPE_
{
    SEK_UPDATE_EVENT_TYPE_UNDEFINED         = 0x00,
    SEK_UPDATE_EVENT_TYPE_SEK               = 0x01,
    SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI  = 0x02,
    SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST      = 0x03, /* used in Unicast mode, to fetch service list update from cloud for active user profile*/
    SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST     = 0x04, /* used in DTH mode, to fetch service list from cloud for active user profile*/
    SEK_UPDATE_EVENT_TYPE_CLIENT_TOKEN      = 0x05, /*called during user profile switch, to get new client token which will be passed in CHANNEL query*/
    SEK_UPDATE_EVENT_TYPE_LAST
} SEK_UPDATE_EVENT_TYPE;

typedef struct _DP_SEK_CHANNEL_LIST_PL_
{
    uint32_t svc_lcn;
    uint32_t sek_value;
    char *service_logo_url;
    SERVICE_REF serv_ref;
    char service_name[MAX_SERVICE_NAME];
    uint8_t service_type;
    uint32_t db_service_type;
    char *app_info;
    uint16_t app_info_len;
    uint8_t service_in_active_profile;
} DP_SEK_CHANNEL_LIST_PL;

typedef struct _DP_SEK_LCN_UPDATE_PL_
{
    uint32_t svc_lcn;
    union
    {
        uint32_t sek_value;
        char * service_logo_url;
    }update_data;
} DP_SEK_LCN_UPDATE_PL;


typedef struct _DP_PL_SERVICE_SEK_UPDATE_BY_LCN_
{
    TAG user_data;
    SEK_UPDATE_EVENT_TYPE update_event;
    union
    {
        DP_SEK_LCN_UPDATE_PL *sek_lcn_array;
        DP_SEK_CHANNEL_LIST_PL *sek_channel_list_array;
    }sek_update_data;

    USHORT number_of_services;
    USHORT total;
    bool partial;
    SEK_UPDATE_DONE_CLBK update_finished;
} DP_PL_SERVICE_SEK_UPDATE_BY_LCN;

#endif /* _DP_DB_SERVICE_H_ */

