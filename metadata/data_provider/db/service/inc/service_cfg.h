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
*  Project Name        :EMD Service
*  Task/Module Name    :Configuration
*  File Name           :service_cfg.h
*  Author              :Johnson J & D.G.Patel
*  Originated          :17-Sep-2013
*
*  Description         :Configurations for EMD Component.
*
******************************************************************************/
#ifndef _INC_SERVICE_CFG_
#define _INC_SERVICE_CFG_

#include <stdbool.h>

#define DBS_CONFIG_FILE                     ("db_service.cfg")
#define MAX_SERVER_IP_LENGTH                (20)
#define MAX_LANGUAGE_NAME_LENGTH            (4)
#define MAX_PRICE_INFO_DELIMITER_LENGTH     (8)

/* Default commit transaction threshold for service entries to be committed */
#define DEFAULT_COMMIT_TRANSACTION_THRESHOLD_FOR_SERVICE    (500)

/* default value for the cache_size pragma for db_service */
#define DEFAULT_DB_PAGE_CACHE_SIZE                          (100)
#define DEFAULT_DB_AUTO_WAL_CHECKPOINT_SIZE                 (500)
#define DEFAULT_IS_PRICE_EXPECTED_FROM_SERVICE_NAME         (false)

typedef enum _DBS_SERVICE_SOURCE_
{
    DBS_SERVICE_SOURCE_START    = 0,

    DBS_SERVICE_SOURCE_ALL      = 1,
    DBS_SERVICE_SOURCE_BAT      = 2,
    DBS_SERVICE_SOURCE_SDT      = 3,
    DBS_SERVICE_SOURCE_CMDC     = 4,

    DBS_SERVICE_SOURCE_END      = 5,
} DBS_SERVICE_SOURCE;

/* Structure which defines all service configurations */
typedef struct _DBS_CONFIGURATIONS_
{
    /* Identifies the service schema to be used */
    uint32_t schema_version;

    /* Bouquet ID for BAT */
    uint32_t service_bouquet_id;

    /* Language in which to fetch service name and description */
    uint8_t service_si_language[MAX_LANGUAGE_NAME_LENGTH];

    /* Maximum size of service DB permitted by project. Size should be specified in bytes */
    uint32_t total_db_space;

    /* Indicates to that BAT service needs to be added in service DB. */
    bool enable_bat_services;

    /* Indicates to that home network SDT (SDT Actual & Others) service needs to be added in service DB */
    bool enable_sdt_services;

    /* Indicates that service list from CMDC should be considered */
    bool enable_cmdc_services;

    /* Indicate to include other network services from SDT */
    bool enable_ons_services;

    /* Allows manual addition of service from user via EPG */
    bool enable_user_services;

    /* Indicates primary source of information. Based on this new services are added in service DB */
    DBS_SERVICE_SOURCE primary_service_source;

    /* Indicate the preferred source for acquiring service list.*/
    DBS_SERVICE_SOURCE default_source_preference;

    /* Default source to be considered while providing service list. This is applicable for hybrid services*/
    DBS_SERVICE_SOURCE default_listing_preference;

    /* Region ID to be used for CMDC */
    uint32_t cmdc_region_id;

    /* CMDC Server IP to fetch service list */
    uint8_t cmdc_server_ip[MAX_SERVER_IP_LENGTH];

    /* CMDC Server port to fetch service list */
    uint32_t cmdc_server_port;

    /* Time in minutes to poll CMDC for service update */
    uint32_t cmdc_poll_time;

    /* MAX cache service entries to be commited */
    uint32_t max_cache_service_to_commit;

    /* default value for the cache_size pragma for db_service */
    int32_t db_page_cache_size;

    /* db_wal_autocheckpoint_size for db_service */
    int32_t db_wal_auto_check_point_size;

    /* frequency to update service viewed duration */
    int32_t serv_duration_update_frequency;

    /* max no of most viewed services */
    uint8_t max_most_viewed_services;

    /* Indicates if price info included in service name */
    bool is_price_info_expected_from_service_name;

    /* Price delimiter expected for price info in service name */
    uint8_t price_delimiter[MAX_PRICE_INFO_DELIMITER_LENGTH];

    /* Free delimiter expected for price info in service name */
    uint8_t free_delimiter[MAX_PRICE_INFO_DELIMITER_LENGTH];

} DBS_CONFIGURATIONS;

extern DBS_CONFIGURATIONS g_dbs_configurations;

/******************************************************************************
 *  Function Name : DBS_CFG_ReadConfigValues
 *****************************************************************************/
 /*!
 *  \brief           This function initializes the configuration
 *                   parameters of EMD service.
 *
 *  \param[in]       void
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
*****************************************************************************/
SYSTEM_STATUS DBS_CFG_ReadConfigValues(void);

#endif /* _INC_SERVICE_CFG_ */

