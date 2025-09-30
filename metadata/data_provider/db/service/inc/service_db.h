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
*  Task/Module Name     : SERVICE
*  File Name            : service_db.h
*  Author               : Pravallika Choudhary T
*  Originated           : 22-Aug-2013
*
*  Description          : Handles updattion of service database
*
******************************************************************************/
#ifndef _DBS_DB_H_
#define _DBS_DB_H_

/* Macros to build and get delivery and sub-delivery types for services */
#define DBS_BUILD_DELIVERY_TYPE_FOR_DB(delivery_type, sub_type)     ((sub_type & 0xFF) << 16) | (delivery_type & 0xFFFF)
#define DBS_GET_DELIVERY_TYPE_FROM_DB_VALUE(db_delivery_type)       (db_delivery_type & 0xFFFF)
#define DBS_GET_DELIVERY_SUB_TYPE_FROM_DB_VLAUE(db_delivery_type)   ((db_delivery_type >> 16) & 0xFF)
#define DBS_CMDC_MAX_NO_OF_LOCATORS                                 (16)


typedef struct _CMDC_SERVICE_ID_LIST
{
    UBYTE *cmdc_service_list[DBS_CMDC_MAX_NO_OF_LOCATORS];
    ULONG cmdc_service_id_length[DBS_CMDC_MAX_NO_OF_LOCATORS];
    ULONG no_of_services;
    ULONG index;
} CMDC_SERVICE_ID_LIST;

typedef struct _SERVICE_VIEWED_DURATION
{
    uint32_t    duration;
    SERVICE_REF service_reference;
}SERVICE_VIEWED_DURATION;

typedef struct _SERVICE_VIEWED_INFO
{
    uint32_t no_of_services;
    SERVICE_VIEWED_DURATION *new_duration;
} SERVICE_VIEWED_INFO;

typedef struct _SERVICE_LIST_BLOCKED
{
    uint16_t no_of_services;
    uint16_t *pseudo_ch;
} SERVICE_LIST_BLOCKED;

/******************************************************************************
 *  Function Name : DBS_DB_Init
 *****************************************************************************/
 /*!
 *  \brief            Initiailizes and opens all service related DBs
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              Service DB is not initilized
 *
 *  \post             Service DB is initialized
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_Init(void);

/******************************************************************************
 *  Function Name : DBS_DB_BATUpdate
 *****************************************************************************/
 /*!
 *  \brief            Updates BAT information in to db
 *
 *  \param[in]        service_info - BAT information
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              BAT information is not Updated in database
 *
 *  \post             BAT information is Updated in database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_BATUpdate(DBS_SERVICE_INFO *service_info);

/******************************************************************************
 *  Function Name : DBS_DB_UpdateDB
 *****************************************************************************/
 /*!
 *  \brief            Updates all tables from new_db_service.db to db_service.db
 *
 *  \param[in]        new_db_path - Path where new service DB gets downloaded in IPC
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              New service DB tables not updated to actual service DB
 *
 *  \post             New service DB tables updated to actual service DB
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_UpdateDB(char *new_db_path);

/******************************************************************************,
 *  Function Name : DBS_DB_UpdateSDTInfo
 *****************************************************************************/
 /*!
 *  \brief            Updates sdt service information
 *
 *  \param[in]        service_info - SDT service information
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              SDT service information is not updated in db
 *
 *  \post             SDT service information is  updated in db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_UpdateSDTInfo(
                        DBS_SERVICE_INFO * service_info);

SYSTEM_STATUS DBS_DB_SetAllServicePriority(void);

/******************************************************************************
 *  Function Name : DBS_DB_SetHybridService
 *****************************************************************************/
 /*!
 *  \brief            Sets Hybrid flag
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              Hybrid flag is not set
 *
 *  \post            Hybrid flag is set
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_SetHybridService(void);

/******************************************************************************
 *  Function Name : DBS_DB_BATInsert
 *****************************************************************************/
 /*!
 *  \brief            Inserts BAT information in to db
 *
 *  \param[in]        service_info - BAT information
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              BAT information is not present in database
 *
 *  \post             BAT information is present in database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_BATInsert(
                    DBS_SERVICE_INFO * service_info);

/******************************************************************************
 *  Function Name : DBS_DB_UpdateServiceMediaAndServiceKey
 *****************************************************************************/
 /*!
 *  \brief            Update s_media and service key information in service.db
 *
 *  \param[in]        channel logo db file name and path
 *
 *  \return           DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
 *
 *  \pre              s_media information is not present in database
 *
 *  \post             s_mdia information is present in database
 *
 *****************************************************************************/
#ifdef ENABLE_FEATURE_ENC
SYSTEM_STATUS DBS_DB_UpdateServiceMediaAndServiceKey(void * payload);
#endif

/******************************************************************************
 *  Function Name : DBS_DB_UpdateMediaAndServiceKeyByLCN
 *****************************************************************************/
 /*!
 *  \brief            updates service key
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \param[in]        number_of_services - service count in array.
 *
 *  \param[in]        sek_lcn_array * - servicekey and lcn array.
 *
 *  \param[in]        user_data - user_data to be passed in update_finished callback.
 *
 *  \param[in]        update_finished - callback to report update status.
 *
 *  \pre              service key not updated in db
 *
 *  \post             new service keys are updated in db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_UpdateMediaAndServiceKeyByLCN(void * payload);

/******************************************************************************
 *  Function Name : DBS_DB_UpdateServiceInActiveProfile
 *****************************************************************************/
 /*!
 *  \brief            In service db's field - s_SystemFlags_2, resets
 *                    SERVICE_IN_ACTIVE_PROFILE bit for all service records.
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \param[in]        is_set_service_in_active_profile_bit
 *                    - true - set all services SERVICE_IN_ACTIVE_PROFILE bit as valid.
 *                    - false -set all services SERVICE_IN_ACTIVE_PROFILE bit as invalid.
 *
 *  \pre              service db with service records.
 *
 *  \post             BIT_SERVICE_IN_ACTIVE_PROFILE are updated in service db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_UpdateServiceInActiveProfile(BOOLEAN is_set_service_in_active_profile_bit);

/******************************************************************************
 *  Function Name : DBS_DB_UpdateSystemFlag
 *****************************************************************************/
 /*!
 *  \brief            updates system flag
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        db_service_type - system_flag will be updated for all
 *                      specified service type if IGNORE_DB_SERVICE_TYPE not passed.
 *                      It should not be combination of DBS_DB_SERVICE_TYPE mask.
 *
 *  \param[in]        service_triplet - system_flag will be updated for the
 *                      specified service if IGNORE_SERVICE_TRIPLET not passed.
 *
 *  \param[in]        system_flag_to_reset - system_flag will be reset.
 *
 *  \param[in]        system_flag_to_set - system_flag will be reset.
 *
 *  \pre              system flag is updated in db
 *
 *  \post             old system flag info in db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_UpdateSystemFlag(DBS_DB_SERVICE_TYPE db_service_type,
                                      sqlite_int64        service_triplet,
                                      uint32_t            system_flag_to_reset,
                                      uint32_t            system_flag_to_set);

/******************************************************************************
 *  Function Name : DBS_DB_UpdateCMDCServiceID
 *****************************************************************************/
 /*!
 *  \brief            updates cmdc service id
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        system_flag,serv_ref
 *
 *  \pre              system flag is updated in db
 *
 *
 *  \post             old system flag info in db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_UpdateCMDCServiceID(
                        char *        cmdc_service_id,
                        ULONG           cmdc_service_id_length,
                        SERVICE_REF     service_reference);

/******************************************************************************
 *  Function Name : DBS_DB_UpdateDeliveryType
 *****************************************************************************/
 /*!
 *  \brief            updates delivery type
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        nw_id,ts_id,delivery_type
 *
 *  \pre              delivery type is updated in db
 *
 *  \post             delivery type info in db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_UpdateDeliveryType(
                        uint16_t    nw_id,
                        uint16_t    ts_id,
                        uint8_t     delivery_type);

/******************************************************************************
 *  Function Name : DBS_DB_InsertCMDCServInfo
 *****************************************************************************/
 /*!
 *  \brief            Sets CMDC service related information.
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre             CMDC service info not set in DB
 *
 *  \post            CMDC service info not set in DB
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_InsertCMDCServInfo(
                            DBS_SERVICE_INFO * service_info);

/******************************************************************************
 *  Function Name : DBS_DB_UpdateCMDCServInfo
 *****************************************************************************/
 /*!
 *  \brief            Updates BAT information in to db
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        pseudo_ch,genre_value
 *
 *  \pre              CMDC service info not updated in DB
 *
 *  \post             CMDC service info updated in DB
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_UpdateCMDCServInfo(DBS_SERVICE_INFO *service_info);

/******************************************************************************
 *  Function Name : DBS_DB_InsertDelivery
 *****************************************************************************/
 /*!
 *  \brief            Delete delivery by pseudo channel
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        pseudo_ch,genre_value
 *
 *  \pre              Genre information is not Updated in database
 *
 *  \post             Genre information is Updated in database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_InsertDelivery(
                        SERVICE_REF *   serv_ref,
                        uint32_t        delivery_type,
                        char *          delivery,
                        uint32_t        delivery_length);

/******************************************************************************
 *  Function Name : DBS_DB_DeleteDelivery
 *****************************************************************************/
 /*!
 *  \brief            Delete delivery by type or service or old service
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        db_service_type,service_triplet,delete_old_delivery
 *
 *  \pre              Delivery information is present in database
 *
 *  \post             Delivery information is deleted from database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_DeleteDelivery(DBS_DB_SERVICE_TYPE db_service_type,
                                    sqlite_int64        service_triplet,
                                    bool                delete_old_delivery);

/******************************************************************************
 *  Function Name : DBS_DB_Insert_Genre
 *****************************************************************************/
 /*!
 *  \brief            Updates BAT information in to db
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        pseudo_ch,genre_value
 *
 *  \pre              Genre information is not Updated in database
 *
 *  \post             Genre information is Updated in database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_Insert_Genre(
                        uint16_t    pseudo_ch,
                        uint16_t    genre_value);

/******************************************************************************
 *  Function Name : DBS_DB_DeleteGenreByLCN
 *****************************************************************************/
 /*!
 *  \brief            Deletes genre for given pseudo channel
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        original_network_id,transport_stream_id
 *
 *  \pre              Genre info of particular SDT services is present in db
 *
 *  \post             Genre info of particular SDT services is deleted from db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_DeleteGenreByLCN(uint16_t pseudo_ch);

/******************************************************************************
 *  Function Name : DBS_DB_DeleteSDTGenre
 *****************************************************************************/
 /*!
 *  \brief            Deletes blocked info from db
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        original_network_id,transport_stream_id
 *
 *  \pre              Genre info of particular SDT services is present in db
 *
 *  \post             Genre info of particular SDT services is deleted from db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_DeleteSDTGenre(
                        uint16_t original_network_id,
                        uint16_t transport_stream_id);

/******************************************************************************
 *  Function Name : DBS_DB_FAVInsert
 *****************************************************************************/
 /*!
 *  \brief            Inserts favourite info in db
 *
 *  \param[in]          pseudo_ch----------lcn
                        user_id------------favourite user_id
                        sequence_number,----------slot number in NVRAM
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              Favourite info is not in db
 *
 *  \post             Favourite info is inserted into db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_FAVInsert(
                    uint16_t    pseudo_ch,
                    uint8_t     user_id,
                    uint16_t    sequence_number);

/******************************************************************************
 *  Function Name : DBS_DB_FAVUpdate
 *****************************************************************************/
 /*!
 *  \brief            Update favourite info in db
 *
 *  \param[in]          pseudo_ch----------lcn
                        user_id------------favourite user_id
                        sequence_number,----------slot number in NVRAM
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              Favourite info is available in db
 *
 *  \post             Favourite info is update to new value into db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_FAVUpdate(
                    uint16_t    pseudo_ch,
                    uint8_t     user_id,
                    uint16_t    sequence_number);

/******************************************************************************
 *  Function Name : DBS_DB_FAVDelete
 *****************************************************************************/
 /*!
 *  \brief            Deletes favourite info in db
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              Favourite info is not in db
 *
 *  \post             Favourite info is deleted into db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_FAVDelete(void);

/******************************************************************************
 *  Function Name : DBS_DB_BLKInsert
 *****************************************************************************/
 /*!
 *  \brief            Inserts blocked info in db
 *
 *  \param[in]          pseudo_ch----------lcn
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              blocked info is not in db
 *
 *  \post             blocked info is inserted into db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_BLKInsert(uint16_t pseudo_ch);

/******************************************************************************
 *  Function Name : DBS_DB_BLKDelete
 *****************************************************************************/
 /*!
 *  \brief            Deletes blocked info from db
 *
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              blocked info is present in db
 *
 *  \post             blocked info is deleted from db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_BLKDelete(void);

/******************************************************************************
 *  Function Name : DBS_DB_ConnectedBLKInsert
 *****************************************************************************/
 /*!
 *  \brief            Inserts blocked LCN into CONNECTED_BLOCKED table of
 *                    service db
 *
 *  \param[in]        pseudo_ch----------lcn
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              blocked info is not in db
 *
 *  \post             blocked info is inserted into db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_ConnectedBLKInsert(SERVICE_LIST_BLOCKED *service_list);

/******************************************************************************
 *  Function Name : DBS_DB_ConnectedBLKDelete
 *****************************************************************************/
 /*!
 *  \brief            Deletes all blocked LCNs from CONNECTED_BLOCKED table of
 *                    service db
 *
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              blocked info is present in db
 *
 *  \post             blocked info is deleted from db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_ConnectedBLKDelete(void);

/******************************************************************************
 *  Function Name : DBS_DB_ConnectedBLKDeleteByLCN
 *****************************************************************************/
 /*!
 *  \brief            Deletes given blocked LCN from CONNECTED_BLOCKED table of
 *                    service db
 *
 *  \param[in]        pseudo_ch----------lcn
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              blocked info is present in db
 *
 *  \post             blocked info is deleted from db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_ConnectedBLKDeleteByLCN(uint16_t pseudo_ch);

/******************************************************************************
 *  Function Name : DBS_DB_UpdateHybridAndPriorityFlags
 *****************************************************************************/
 /*!
 *  \brief            Deletes blocked info from db
 *
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        db_service_type - bouquet type for which servilce list was
 *                                   updated.
 *
 *  \pre              blocked info is present in db
 *
 *  \post             blocked info is deleted from db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_UpdateHybridAndPriorityFlags(DBS_DB_SERVICE_TYPE db_service_type);

/******************************************************************************
 *  Function Name : DBS_DB_IsServiceTypeMatched
 *****************************************************************************/
 /*!
 *  \brief            Gets the service type of the given service triplet
 *
 *
 *  \return           Returns whether the service type of requested input matched
 *
 *  \pre              Service type is not known
 *
 *  \post             Service type is fetched from the service db.
 *
 *****************************************************************************/
bool  DBS_DB_IsServiceTypeMatched(const SERVICE_REF *service_ref, DBS_DB_SERVICE_TYPE service_type);

SYSTEM_STATUS DBS_DB_EnableAllEITScheduleInfo(void);

SYSTEM_STATUS DBS_DB_DisableAllEITScheduleInfo(void);

SYSTEM_STATUS DBS_DB_DisableEITScheduleInfo(uint8_t delivery_tag);

ULONG DBS_DB_GetSystemFlagFromDBServiceType(
                                DBS_DB_SERVICE_TYPE db_service_type);

SERVICE_DELIVERY_TYPE DBS_DB_GetServiceDeliveryType(uint8_t delivery_tag);

DBS_DB_SERVICE_TYPE DBS_DB_GetDBServiceTypeFromDeliveryType(SERVICE_DELIVERY_TYPE serv_type);

DBS_DB_SERVICE_TYPE DBS_DB_GetDBServiceTypeFromDeliveryTag(uint8_t delivery_tag);

/******************************************************************************
 *  Function Name : DBS_DB_OpenDB
 *****************************************************************************/
 /*!
 *  \brief            Open the DB and return the handle
 *
 *
 *  \return           Returns SYSTEM_STATUS
 *
 *  \pre              Db is not opened
 *
 *  \post             Db is opened
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_OpenDB(
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **          db_handle);

/******************************************************************************
 *  Function Name : DBS_DB_WalCheckPoint
 *****************************************************************************/
 /*!
 *  \brief            If the write-ahead log is enabled (via the journal_mode pragma), this pragma causes a
 *                      checkpoint operation to run on database database, or on all attached databases if
 *                      database is omitted. If write-ahead log mode is disabled, this pragma is a harmless no-op.
 *
 *  \return           Returns SYSTEM_STATUS
 *
 *  \pre              Db is opened
 *
 *  \post             All content of "db_service.db-wal" will be transferred to "db_service.db".
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_WalCheckPoint(void);


SYSTEM_STATUS DBS_DB_GetServiceByTripletMask(SERVICE_REF        service_ref,
                                             SERVICE_CALLBACK   clbk_fn,
                                             void               *user_info);

/******************************************************************************
 *  Function Name : DBS_DB_GetLoadingStage
 *****************************************************************************/
 /*!
 *  \brief            Gets the EIT loading stage of the service
 *
 *  \param[in]        service_ref
 *
 *  \param[out]       loading_stage
 *
 *  \return           Returns SYSTEM_STATUS
 *
 *  \pre              loading_stage is empty
 *
 *  \post             loading_stage is filled with the proper value
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_GetLoadingStage(
                        SERVICE_REF service_ref,
                        ULONG       *loading_stage);

/******************************************************************************
 *  Function Name : DBS_DB_SetLoadingStage
 *****************************************************************************/
 /*!
 *  \brief            Set the loading stage
 *
 *  \param[in]        service_ref
 *
 *  \param[in]        loading_stage
 *
 *  \return           Returns SYSTEM_STATUS
 *
 *  \pre              system_flag has old data
 *
 *  \post             system_flag is updated with new loading stage
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_SetLoadingStage(
                        SERVICE_REF service_ref,
                        ULONG       loading_stage);

/******************************************************************************
 *  Function Name : DBS_DB_GetServiceInfo
 *****************************************************************************/
 /*!
 *  \brief            Get the service info by filter
 *
 *  \param[in]        filer
 *
 *  \param[out]       svc_info
 *
 *  \return           Returns SYSTEM_STATUS
 *
 *  \pre              svc_info is empty
 *
 *  \post             svc_info is filled with the proper value mentioned above
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_GetServiceInfo(DBS_GET_SERVICE_INFO_FILTER *filter,
                                    DBS_SERVICE_INFO            *svc_info);

/******************************************************************************
 *  Function Name : DBS_DB_GetServiceInfoCb
 *****************************************************************************/
 /*!
 *  \brief            Get the services and call the clbk_fn function
 *
 *  \param[in]        filer
 *
 *  \param[out]       clbk_fn
 *
 *  \return           Returns SYSTEM_STATUS
 *
 *  \pre              clbk_fn is not called
 *
 *  \post             clbk_fn is called with service info
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_GetServiceInfoCb(DBS_GET_SERVICE_INFO_FILTER *filter,
                                      SERVICE_CALLBACK            clbk_fn,
                                      void                        *user_info);

/******************************************************************************
 *  Function Name : DBS_DB_GetAndUpdateLoadingStage
 *****************************************************************************/
 /*!
 *  \brief            Update the loading stage
 *
 *  \param[in]        service_ref
 *
 *  \param[in]        eit_type
 *
 *  \return           Returns SYSTEM_STATUS
 *
 *  \pre              system_flag has old data
 *
 *  \post             system_flag is updated with new loading stage
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_GetAndUpdateLoadingStage(
                                SERVICE_REF service_ref,
                                ULONG       eit_type);

SYSTEM_STATUS DBS_DB_GetCMDCServiceIdList(
                    ULONG                   no_of_services,
                    SERVICE_REF             *service_triplet_list,
                    CMDC_SERVICE_ID_LIST    *service_id_list);

STATUS DBS_DB_BeginTransaction(void);

STATUS DBS_DB_CommitTransaction(BOOLEAN forced);

sqlite3_stmt *DBS_DB_ONSGetStoredStmt(void);

SYSTEM_STATUS DBS_DB_ONSUpdateInfo(sqlite_int64 service_triplet,
                                   ULONG        system_flags,
                                   USHORT       display_order,
                                   USHORT       lcn,
                                   USHORT       descriptor_index);

SYSTEM_STATUS DBS_DB_ONSFlushScanList(void);

SYSTEM_STATUS DBS_DB_ONSResetService(DBS_DB_SERVICE_TYPE db_service_type,
    SERVICE_DELIVERY_TYPE serv_del_type);

SYSTEM_STATUS DBS_DB_GetCMDCServiceRef(SERVICE_REF  *service_ref,
                                       UBYTE        *cmdc_service_id);

/******************************************************************************
 *  Function Name : DBS_DB_DeleteGenre
 *****************************************************************************/
 /*!
 *  \brief            Remove genre by service type mask
 *
 *  \param[in]        db_service_type
 *
 *  \param[in]        is_old_genre
 *
 *  \return           Returns SYSTEM_STATUS
 *
 *  \pre              Genre will be present
 *
 *  \post             Genre will be removed
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_DeleteGenre(DBS_DB_SERVICE_TYPE    db_service_type,
                                 bool                   is_old_genre);

/******************************************************************************
 *  Function Name : DBS_DB_RemoveService
 *****************************************************************************/
 /*!
 *  \brief            Remove services by service type mask
 *
 *  \param[in]        db_service_type
 *
 *  \param[in]        is_old_service
 *
 *  \param[out]       old_service_count
 *
 *  \return           Returns SYSTEM_STATUS
 *
 *  \pre              service will be present
 *
 *  \post             service will be removed
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_RemoveService(DBS_DB_SERVICE_TYPE  db_service_type,
                                   bool                 is_old_service,
                                   uint16_t             *old_service_count);

/******************************************************************************
 *  Function Name : DBS_DB_GetNumberOfService
 *****************************************************************************/
 /*!
 *  \brief            Gets the number of services present
 *
 *  \param[in]        filter
 *
 *  \param[out]       service_count
 *
 *  \return           Returns SYSTEM_STATUS
 *
 *  \pre              service_count is empty
 *
 *  \post             service_count is filled with the filter passed
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_GetNumberOfService(DBS_GET_NUM_SERVICE_FILTER  *filter,
                                        uint16_t                    *service_count);

/******************************************************************************
 *  Function Name : DBS_DB_InsertREFServInfo
 *****************************************************************************/
 /*!
 *  \brief            Sets REF service related information.
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre             REF service info not set in DB
 *
 *  \post            REF service info set in DB
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_InsertREFServInfo(
                            DBS_REF_SERVICE_INFO * service_info);
#ifdef ENABLE_UPDATE_VIEWED_DURATION
/******************************************************************************
 *  Function Name : DBS_DB_UpdateViewedDuration
 *****************************************************************************/
 /*!
 *  \brief            updates viewed duration
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \param[in]        viewed_info
 *
 *  \pre              viewed duration is not updated in db
 *
 *  \post             viewed duration is updated in db
 *
 *****************************************************************************/

SYSTEM_STATUS DBS_DB_UpdateViewedDuration(SERVICE_VIEWED_INFO *viewed_info);
#endif
#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
/******************************************************************************
 *  Function Name : DBS_DB_IsServiceListAvailable
 *****************************************************************************/
 /*!
 *  \brief            This API returns whether service list is available or not
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    SQLITE_OK - Request executed successfully.
 *                    sqlite error - Unknown error occurred.
 *
 *  \pre              *pIsServiceListAvailable by default is false
 *
 *  \post             *pIsServiceListAvailable is filled true/false based on
 *                    service list availabilty
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_IsServiceListAvailable(bool *pIsServiceListAvailable);

/******************************************************************************
 *  Function Name : DBS_DB_UpdateMedia
 *****************************************************************************/
 /*!
 *  \brief            updates the s_Media based on MDM_ENC_API_ServiceLogoTocSupported()
 *
 *  \return           DP_API_STATUS_OK - when updated properly
 *                    DP_API_STATUS_NOT_OK - when failed to update
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_DB_UpdateMedia(void);
#endif

/******************************************************************************
 *  Function Name : DBS_DB_GetServiceLogoFilePath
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
SYSTEM_STATUS DBS_DB_GetServiceLogoFilePath(DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file);

#endif /* _DBS_DB_H_ */

