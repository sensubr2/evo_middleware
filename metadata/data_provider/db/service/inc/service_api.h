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
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Service
*  File Name            : service_api.h
*  Author               : Pravallika Choudhary T & D. G. Patel
*  Originated           : 22-Aug-2013
*
*  Description          : Interfaces to the EMD Module
*                         to cater companion device as well as Epg's requests.
*
******************************************************************************/
#ifndef _SERVICE_API_H_
#define _SERVICE_API_H_

/* ANSI includes */
#include <stdbool.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API Includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidbm.h"

#define DBS_DB_SERVICE_LOGO_MAX_LEN             (256)

/* Enum for types of database. */
typedef enum _DBS_DB_TYPE
{
    DBS_DB_TYPE_UNDEF   = 0,

    DBS_DB_FAVDB        = 1,    /* Favourite database */
    DBS_DB_BLKDB        = 2,    /* Blocked database */
    DBS_DB_SERDB        = 3,    /* Service database */

    DBS_DB_LAST         = 4
} DBS_DB_TYPE;

/* Service Table Authorization Status. */
typedef enum _DBS_AUTHORIZATION_STATUS
{
    DBS_AUTHORIZATION_STATUS_NONE   = 0,
    DBS_AUTHORIZED_SI_TABLE         = 1,
    DBS_UNAUTHORIZED_SI_TABLE       = 2
} DBS_AUTHORIZATION_STATUS;

/* Enum for type of service */
typedef enum _DBS_DB_SERVICE_TYPE
{
    DBS_DB_SERVICE_TYPE_INVALID     = 0x00,
    DBS_DB_SERVICE_TYPE_SAT         = 0x01,
    DBS_DB_SERVICE_TYPE_IP          = 0x02,
    DBS_DB_SERVICE_TYPE_ONS_STORED  = 0x04,
    DBS_DB_SERVICE_TYPE_ONS_SEARCH  = 0x08,

    /* Add new types above */
    DBS_DB_SERVICE_TYPE_ALL         = 0xFF
} DBS_DB_SERVICE_TYPE;


typedef enum _SERVICE_FETCH_MASK_
{
    SERVICE_FETCH_MASK_INVALID              = 0x00,
    SERVICE_FETCH_MASK_TRIPLET              = 0x01,
    SERVICE_FETCH_MASK_TRIPLET_MASK         = 0x02,
    SERVICE_FETCH_MASK_LCN                  = 0x04,
    SERVICE_FETCH_MASK_FLAGS_WHICH_SET      = 0x08,
    SERVICE_FETCH_MASK_FLAGS_WHICH_NOT_SET  = 0x10
} SERVICE_FETCH_MASK;

/* Payload structure for 'EVENT_DBS_BAT_UPDATED' event. */
typedef struct _DBS_PL_APP_NEW_BAT_SUB_TABLE
{
    uint16_t    bouquet_id;     /* Bouquet ID */
    uint16_t    list_size;      /* Number of BAT services */
    bool        is_bat_changed; /* BAT change information status */
} DBS_PL_APP_NEW_BAT_SUB_TABLE;

/* Payload structure for 'EVENT_DBS_SDT_UPDATED' event. */
typedef struct _DBS_PL_APP_NEW_SDT_SUB_TABLE
{
    uint16_t ts_id;   /* Transport stream ID */
    uint16_t on_id;   /* Original netwrk ID */
} DBS_PL_APP_NEW_SDT_SUB_TABLE;

/*
 * Payload structure for 'EVENT_DBS_NIT_SUB_TABLE_SIGN_FAILED' &
 * 'EVENT_DBS_NIT_UPDATED' events.
 */
typedef struct _DBS_PL_APP_NEW_NIT_SUB_TABLE
{
    bool        enable_bouquet; /* Holds information to validate the collection of BAT services */
    uint16_t    network_id;     /* Network ID */
} DBS_PL_APP_NEW_NIT_SUB_TABLE;

/* Payload structure for 'EVENT_DBS_SVC_LIST_STATUS' */
typedef struct _DBS_PL_APP_SVC_LIST_STATUS_
{
    bool                        is_bat_changed;         /* BAT change information status */
    uint16_t                    bouquet_id;             /* Bouquet ID */
    uint16_t                    list_size;              /* Number of BAT services */
    SERVICE_LIST_ACQ_STATUS     serv_list_acq_status;   /* Service list acquisition status */
} DBS_PL_APP_SVC_LIST_STATUS;

/* Information for NIT table status */
typedef struct _DBS_UNAUTHORIZE_NIT_TABLE_STATUS
{
    DBS_AUTHORIZATION_STATUS        nit_authorization_status; /* Authorization status */
    DBS_PL_APP_NEW_NIT_SUB_TABLE    unauthorized_nit_payload; /* NIT Payload */
} DBS_UNAUTHORIZE_NIT_TABLE_STATUS;

/*! \brief Payload structure for new EIT-ref subtable */
typedef struct _DBS_PL_APP_NEW_EIT_REF_SUB_TABLE
{
    SERVICE_REF service;
} DBS_PL_APP_NEW_EIT_REF_SUB_TABLE;

 /*! \brief  payload structure for new EIT-schedule subtable. */
typedef struct _DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE
{
    SERVICE_REF service;
    EIT_SCHED_DAYS days;
} DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE;

/*
 * Payload structure for 'EV_NEW_CHANNEL_DEFINITION_EX' &
 * 'EVENT_DBS_ONS_NEW_CHANNEL_FOUND' events.
 */
typedef struct _DBS_PL_APP_NEW_CHANNEL_FOUND
{
    uint16_t    no_of_services;     /* Number of services collected */
    SCAN_RESULT *scan_result;       /* Scan result for the services */
} DBS_PL_APP_NEW_CHANNEL_FOUND;

/*
 * Payload structure for 'EV_NETWORK_SEARCH_MODE_STOP' &
 * 'EVENT_DBS_ONS_SEARCH_STOP' events.
 */
typedef struct _DBS_PL_APP_SEARCH_MODE_STOP
{
    USHORT    tsFound;
    USHORT    tsTotal;
} DBS_PL_APP_SEARCH_MODE_STOP;

/*! \brief Structure that holds the filtered service list.
 *  While populating the list, the user of this service manager module should
 *  pass in the structure with allocated \b cache_index of size \b num_services.
 *  Service Manager module fills in the \b cache_index.
    */
typedef struct _DBS_FILTERED_LIST
{
    /*! Size of service_index array during input and the maximum number of
        filtered services as output */
    USHORT num_services;
    USHORT start_index;
    USHORT *service_index;  /*!< Pointer to the store the service_index array */
    unsigned long long *service_triplet; /*!< Pointer to the store the servive triplet array */
    USHORT *total_result; /* total result available without applying the start_index and num_services */
} DBS_FILTERED_LIST;

typedef struct _DBS_GET_SERVICE_INFO_FILTER_
{
    SERVICE_REF         serv_ref;
    USHORT              lcn;
    ULONG               flags_which_set;
    ULONG               flags_which_not_set;
    SERVICE_FETCH_MASK  fetch_type_mask;
} DBS_GET_SERVICE_INFO_FILTER;

typedef struct _DBS_GET_NUM_SERVICE_FILTER_
{
    SERVICE_REF         serv_ref;
    ULONG               flags_which_set;
    ULONG               flags_which_not_set;
    SERVICE_FETCH_MASK  fetch_type_mask;
} DBS_GET_NUM_SERVICE_FILTER;

typedef struct _DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER_
{
    SERVICE_REF serv_ref;
    UBYTE logo_file_path[DBS_DB_SERVICE_LOGO_MAX_LEN];
} DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER;

/******************************************************************************
 *  Function Name : DBS_API_UpdateList
 *****************************************************************************/
 /*!
 *  \brief            Updates favourite/blocked info in to db
 *
 *  \param[in]        client_handle.[callback function]
                      db_type [FAV/BLK]
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    OK - Request executed successfully.
 *                    NOT_OK - Unknown error occurred.
 *
 *  \pre              FAV/BLK information is not present in database
 *
 *  \post             FAV/BLK information is present in database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_UpdateList(
                    DBC_CLIENT_HANDLE   client_handle,
                    DBS_DB_TYPE         db_type);

/******************************************************************************
 *  Function Name : DBS_API_CommitList
 *****************************************************************************/
 /*!
 *  \brief            Commits favourite/blocked info into NVRAM and database /
 *                    Copies all tables from new service db to actual service db
 *
 *  \param[in]        EMDS_API_DB_TYPE [FAV/BLK/SER]
                      EMDCLIENT_HANDLE
                      service_list [FAV/BLK/SER] or in case of service list update
 *                                              service_list is new db path.
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    OK - Request executed successfully.
 *                    NOT_OK - Unknown error occurred.
 *
 *  \pre              favourite/blocked information is not updated
 *                     into NVRAM and db /
 *                    service db is not updated with newly downloaded service db
 *
 *  \post             favourite/blocked information is updated into
 *                     NVRAM and db /
 *                    service db is updated with newly downloaded service db
 *****************************************************************************/
SYSTEM_STATUS DBS_API_CommitList(
                    DBC_CLIENT_HANDLE   client_handle,
                    void *              service_list,
                    DBS_DB_TYPE         db_type);

/******************************************************************************
 *  Function Name : DBS_API_GetNITAuthorizationStatus
 *****************************************************************************/
 /*!
 *  \brief            Gets the NIT authorization status.
 *
 *  \param[in]        None.
 *
 *  \param[out]       nit_status.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_GetNITAuthorizationStatus(
                        DBS_UNAUTHORIZE_NIT_TABLE_STATUS * nit_status);

/******************************************************************************
 *  Function Name : DBS_API_SetSITableLoadStatus
 *****************************************************************************/
 /*!
 *  \brief            Update the SI table load status.
 *
 *  \param[in]        table_id.
 *                    load_status
 *
 *  \param[out]       None.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_SetSITableLoadStatus(
                    uint32_t    table_id,
                    bool        load_status);

/******************************************************************************
 *  Function Name : DBS_API_GetSITableLoadStatus
 *****************************************************************************/
 /*!
 *  \brief            Utility function to get the service type mask from type.
 *
 *  \param[in]        table_id.
 *
 *  \param[out]       load_status.
 *
 *  \return           None.
 *
 *****************************************************************************/
void DBS_API_GetSITableLoadStatus(
                    uint32_t    table_id,
                    bool *      load_status);

/******************************************************************************
 *  Function Name : DBS_API_GetServTypeMaskFromServType
 *****************************************************************************/
 /*!
 *  \brief            Utility function to get the service type mask from type.
 *
 *  \param[in]        service_type.
 *
 *  \param[out]       None.
 *
 *  \return           service type mask.
 *
 *****************************************************************************/
uint32_t DBS_API_GetServTypeMaskFromServType(uint32_t service_type);

/******************************************************************************
 *  Function Name : DBS_API_GetServiceTypeFromMask
 *****************************************************************************/
 /*!
 *  \brief            Utility function to get the service type from service type mask
 *
 *  \param[in]        service_type_mask.
 *
 *  \param[out]       None.
 *
 *  \return           service type.
 *
 *****************************************************************************/
uint32_t DBS_API_GetServiceTypeFromMask(uint32_t service_type_mask);

/******************************************************************************
 *  Function Name : DBS_API_EnableAllEITScheduleInfo
 *****************************************************************************/
 /*!
 *  \brief            Enable all the EIT schedule.
 *
 *  \param[in]        None.
 *
 *  \param[out]       None.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_EnableAllEITScheduleInfo(void);

/******************************************************************************
 *  Function Name : DBS_API_DisableAllEITScheduleInfo
 *****************************************************************************/
 /*!
 *  \brief            Disabling all the EIT schedule.
 *
 *  \param[in]        None.
 *
 *  \param[out]       None.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_DisableAllEITScheduleInfo(void);

/******************************************************************************
 *  Function Name : DBS_API_DisableEITScheduleInfo
 *****************************************************************************/
 /*!
 *  \brief            Disabling the EIT schedule based on deliver tag passed.
 *
 *  \param[in]        delivery_tag.[delivery tag on which EIT schedule to be disabled]
 *
 *  \param[out]       None.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_DisableEITScheduleInfo(uint8_t delivery_tag);

/******************************************************************************
 *  Function Name : DBS_API_GetEPGServiceInfoByLocator
 *****************************************************************************/
 /*!
 *  \brief            Gets the EPG Service info for the service locator.
 *
 *  \param[in]        service_locator.[Locator of the service]
 *
 *  \param[out]       serv_info.[EPG service info for the service index passed]
 *                    ex_dvb_serv_info. [Service extended information]
 *                    serv_index. [Index of the service in DB, which is s_DisplayOrder field]
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              Service information is not present in database
 *
 *  \post             Service information is present in database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_GetEPGServiceInfoByLocator(LOCATOR *service_locator,
                    EPG_SERVICE_INFO *serv_info,
                    EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info,
                    USHORT *serv_index);

/******************************************************************************
 *  Function Name : DBS_API_GetEPGServiceInfoByLCN
 *****************************************************************************/
 /*!
 *  \brief            Gets the EPG Service info for the pseudo channel number.
 *
 *  \param[in]        pseudo_ch.[LCN of the service]
 *
 *  \param[out]       serv_info.[EPG service info for the service index passed]
 *                    ex_dvb_serv_info. [Service extended information]
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              Service information is not present in database
 *
 *  \post             Service information is present in database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_GetEPGServiceInfoByLCN(USHORT pseudo_ch,
                    EPG_SERVICE_INFO *serv_info,
                    EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info,
                    USHORT *serv_index);

/******************************************************************************
 *  Function Name : DBS_API_GetEPGServiceInfoForAlternateService
 *****************************************************************************/
 /*!
 *  \brief            Gets the EPG Service info for the alternate instance of the service.
 *
 *  \param[in]        service_locator.[Locator of the service]
 *
 *  \param[out]       serv_info.[EPG service info for the alternate service]
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              Service information is not present in database
 *
 *  \post             Service information is present in database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_GetEPGServiceInfoForAlternateService(
                    LOCATOR *service_locator, EPG_SERVICE_INFO *serv_info);

/******************************************************************************
 *  Function Name : DBS_API_CreateFilteredList
 *****************************************************************************/
 /*!
 *  \brief            Create the filtered list.
 *
 *  \param[in]        db_service_type.
 *                    filter.
 *                    sort_criteria.
 *
 *  \param[out]       filtered_list.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              Service information is not present in database
 *
 *  \post             Service information is present in database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_CreateFilteredList(DBS_DB_SERVICE_TYPE db_service_type,
                    EPG_SERVICE_LIST_FILTER *filter,
                    LIST_SORT_CRITERIA *sort_criteria,
                    DBS_FILTERED_LIST *filtered_list);

/******************************************************************************
 *  Function Name : DBS_API_ResetDb
 *****************************************************************************/
 /*!
 *  \brief            Remove the service present in Service table based on type.
 *
 *  \param[in]        db_service_type.[Type of the service]
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              Service information is not present in database
 *
 *  \post             Service information is present in database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_ResetDb(DBS_DB_SERVICE_TYPE db_service_type);

/******************************************************************************
 *  Function Name : DBS_API_NotifyLangUpdateToClient
 *****************************************************************************/
 /*!
 *  \brief            Notify client about language update (via DBC_NotifyClient).
 *
 *  \param[in]        None.
 *
 *  \param[out]       None.
 *
 *  \return           None.
 *
 *****************************************************************************/
void DBS_API_NotifyLangUpdateToClient(void);

/******************************************************************************
 *  Function Name : DBS_API_UpdateServiceInActiveProfile
 *****************************************************************************/
 /*!
 *  \brief            Updates Service in Active profile bit in systemFlags2 on all service
 *                    records.
 *
 *  \param[in]        is_set_service_in_active_profile_bit
 *                    - true - set all services SERVICE_IN_ACTIVE_PROFILE bit as valid.
 *                    - false -set all services SERVICE_IN_ACTIVE_PROFILE bit as invalid.
 *  \param[out]       None.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *  \pre              service db with service records.
 *
 *  \post             BIT_SERVICE_IN_ACTIVE_PROFILE are updated in service db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_UpdateServiceInActiveProfile(BOOLEAN is_set_service_in_active_profile_bit);

/******************************************************************************
 *  Function Name : DBS_API_GetLogoFilePathUsingServiceRef
 *****************************************************************************/
 /*!
 *  \brief            Retrieves service logo for the given service reference
 *
 *  \param[in]        DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER SERVICE_REF
 *                    - service reference which will be searched as key in service logo db.
 *  \param[out]       DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER logo_file_path.
 *                     - Retrieved logo file name as absolute stored path
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *  \pre              service logo db with records.
 *
 *  \post             None.
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_API_GetLogoFilePathUsingServiceRef(DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file);

#endif /* _SERVICE_API_H_ */

