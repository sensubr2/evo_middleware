/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :EMD Event
*  Task/Module Name    :Configuration
*  File Name           :event_cfg.h
*  Author              :Johnson J
*  Originated          :17/09/2013
*
*  Description         :Configurations for EMD Component.
*
******************************************************************************/
#ifndef __INC_EMD_SERV_CFG__
#define __INC_EMD_SERV_CFG__

#include "apitype.h"

#define DBE_CONFIG_FILE             "db_event.cfg"
#define MAX_SERVER_IP_LENGTH        (20)
#define MAX_LANGUAGE_NAME_LENGTH    (4)

/* Default commit transaction threshold for events to be committed */
#define DEFAULT_COMMIT_TRANSACTION_THRESHOLD_FOR_EVENTS (500)

/* default value for the cache_size pragma for db_event */
#define DEFAULT_DB_PAGE_CACHE_SIZE                      (100)

/* Structure which defines all event configurations */
typedef struct _DBE_CONFIGURATIONS_
{
    /* Identifies the service schema to be used */
    uint32_t schema_version;

    /* Language in which to fetch service name and description */
    uint8_t service_si_language[MAX_LANGUAGE_NAME_LENGTH];

    /* Maximum size of service DB permitted by project. Size should be specified in bytes */
    uint32_t total_db_space;

    /* Acquire EIT schedule info or not */
    bool acquire_eit_schedule;

    /* Acquire EIT pf info or not */
    bool acquire_eit_pf;

    /* Indicate to include other network services from SDT */
    bool acquire_events_from_cmdc;

    /* Schedule depth for EIT schedule */
    uint32_t eit_sch_depth;

    /* Region ID to be used for CMDC */
    uint32_t cmdc_region_id;

    /* CMDC Service IP to fetch service list */
    uint8_t cmdc_server_ip[MAX_SERVER_IP_LENGTH];

    /* CMDC Service port to fetch service list */
    uint32_t cmdc_server_port;

    /* Time in minutes to poll CMDC for service update */
    uint32_t cmdc_poll_time;

    /* Schedule depth for CMDC */
    uint32_t cmdc_sch_depth;

    /* Max Number of days supported in Reverse EPG */
    uint32_t max_no_days_supported_in_repg;

    /* MAX cache event entries to be commited */
    uint32_t max_cache_event_to_commit;

    /* default value for the cache_size pragma for db_event */
    int32_t db_page_cache_size;

} DBE_CONFIGURATIONS;

extern DBE_CONFIGURATIONS g_dbe_configurations;

SYSTEM_STATUS DBE_CFG_InitConfigValues(void);

#endif /* __INC_END_SERV_CFG__ */

