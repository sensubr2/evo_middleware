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
*  File Name            : service.h
*  Author               : Pravallika Choudhary T & D.G.Patel
*  Originated           : 22-Aug-2013
*
*  Description          : Handles BAT SDT data population
*
*******************************************************************************/
#ifndef _SERVICE_INTERNAL_H_
#define _SERVICE_INTERNAL_H_

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* XTV includes */
#include "x37_ctlg.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apisienq.h"
#include "locator.h"
#include "service_common.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/* Internal includes */
#include "db_client_internal.h"
#include "service_api.h"
#include "service_log.h"

#ifndef MAX_THREAD_NAME_LENGTH
#define MAX_THREAD_NAME_LENGTH (24)
#endif

#define SRV_QUERY_SIZE_128                  (128)
#define SRV_QUERY_SIZE_256                  (256)
#define SRV_QUERY_SIZE_1024                 (1024)

#define MAX_PROVIDER_NAME                   (20)

#define MAX_CMDC_SERVICE_ID_SIZE            (25)
#define MAX_CMDC_SERVICE_DESC_LEN           (255)
#define MAX_SUPPORTED_FRONT_ENDS            (2)

/*Payload of new bouquet ID*/
typedef struct _DBS_PL_APP_NEW_BOUQUET_ID
{
    uint16_t bouquet_id; /* Bouquet ID */
} DBS_PL_APP_NEW_BOUQUET_ID;

/* Structure for BAT service information */
typedef struct _DBS_SERVICE_INFO_
{
    SERVICE_REF             serv_ref;                            /* Service reference */
    SERVICE_TYPE            serv_type;                           /* Service type */
    SERVICE_CHANNEL_NUM     pseudo_ch;                           /* Pseudo channel number */
    uint16_t                display_order;                       /* Display order */
    uint8_t                 service_name[MAX_SERVICE_NAME];      /* Service name */
    uint8_t                 service_provider[MAX_PROVIDER_NAME]; /* Service provider name */
    uint8_t                 epg_info_bit;                        /* Epg information */
    SERV_INFO               serv_info;                           /* Service information */
    uint32_t                serv_descr_length;                   /* Service description length */
    char *                  serv_descr;                          /* Service description */
    uint32_t                cmdc_service_id_length;              /* CMDC service ID length */
    char *                  cmdc_service_id;                     /* CMDC service ID */
    uint32_t                drm_attributes_obj_length;           /* DRM attributes length */
    char *                  drm_attributes_obj;                  /* DRM attributes in JSON form */
    uint32_t                media_obj_length;                    /* Media object length */
    char *                  media_obj;                           /* Media object in JSON form */
    uint32_t                service_equivalence_key_length;      /* Service Equivalence Key Length */
    char *                  service_equivalence_key;             /* Service equivalence key */
    uint16_t                app_info_obj_length;                 /* Application info object length */
    char *                  app_info_obj;                        /* Application info object in JSON form */
    uint8_t                 delivery_type;                       /* Delivery type */
    uint32_t                system_flags;                        /* Each bit contains different info */
    uint64_t                system_flags_2;                      /* Each bit contains different info */
    DELIVERY_DESC           delivery_desc;

    uint16_t                descriptor_index;                    /*TS descriptor index*/
    uint32_t                delivery_id;                         /*Network ID used for satellite based filtering*/
    uint8_t                 component_type;                            /* Service component type */
} DBS_SERVICE_INFO;

/* Structure for REF based service information */
typedef struct _DBS_REF_SERVICE_INFO_
{
    SERVICE_REF             serv_ref;                            /* Service reference */
    SERVICE_TYPE            serv_type;                           /* Service type */
    char *                  service_id;                          /* REF service ID */
    uint32_t                service_id_length;                   /* REF service ID length */
    uint32_t                pseudo_ch;                           /* Pseudo channel number */
    uint8_t                 service_name[MAX_SERVICE_NAME];      /* Service name */
    uint8_t                 delivery_type;                       /* Delivery type */
    uint32_t                system_flags;                        /* Each bit contains different info */
    uint32_t                media_obj_length;                    /* Media object length */
    char *                  media_obj;                           /* Media object in JSON form */
} DBS_REF_SERVICE_INFO;

typedef struct _DBS_TS_SERVICE_INFO_
{
    SERVICE_REF         serv_ref;
    SERVICE_CHANNEL_NUM channel_num;
} DBS_TS_SERVICE_INFO;

/* SQLite callback for service request from SERVICE table */
typedef int32_t (*SERVICE_CALLBACK)(DBS_SERVICE_INFO  *serv_info,
                                    void              *user_info);

/******************************************************************************
 *  Function Name : DBS_Init
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    OK - Request executed successfully.
 *                    NOT_OK - Unknown error occurred.
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_Init (void);

/******************************************************************************
 *  Function Name : DBS_EnableAllEITScheduleInfo
 *****************************************************************************/
 /*!
 *  \brief            Handles new SDT notification
 *
 *  \param[in]        payload - ts_id, nw_id
 *  \param[out]        app_sdt_payload - ts_id, nw_id
 *  \param[out]        notify - notification about process
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              SDT data is not populated in the database
 *
 *  \post             SDT data is  populated in the database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_EnableAllEITScheduleInfo(
                            DBS_SERVICE_INFO * svc_info);

/******************************************************************************
 *  Function Name : DBS_GetNITAuthorizationStatus
 *****************************************************************************/
 /*!
 *  \brief            Handles new SDT notification
 *
 *  \param[in]        payload - ts_id, nw_id
 *  \param[out]        app_sdt_payload - ts_id, nw_id
 *  \param[out]        notify - notification about process
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              SDT data is not populated in the database
 *
 *  \post             SDT data is  populated in the database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_GetNITAuthorizationStatus(
                        DBS_UNAUTHORIZE_NIT_TABLE_STATUS* nit_status);

/******************************************************************************
 *  Function Name : DBS_BAT_ProcessNewNIT
 *****************************************************************************/
 /*!
 *  \brief            Handles new NIT notification
 *
 *  \param[in]        payload - network_id.
 *  \param[out]        app_nit_payload - validated network_id
 *  \param[out]        notify - notification about process
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              network id validation is not done.
 *
 *  \post             network id validation is done.
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_BAT_ProcessNewNIT (
                        void *                          payload,
                        DBS_PL_APP_NEW_NIT_SUB_TABLE *  app_nit_payload,
                        bool *                          notify);

/******************************************************************************
 *  Function Name : DBS_BAT_ProcessNITSignFailed
 *****************************************************************************/
 /*!
 *  \brief            Handles new NIT Fail notification
 *
 *  \param[in]        payload - network_id.
 *  \param[out]        app_nit_payload - failed network_id
 *  \param[out]        notify - notification about process
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              NIT authorisation status is not updated
 *
 *  \post             NIT authorisation status is updated
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_BAT_ProcessNITSignFailed(
                        void *                          payload,
                        DBS_PL_APP_NEW_NIT_SUB_TABLE *  app_nit_payload,
                        bool *                          notify);

/******************************************************************************
 *  Function Name : DBS_BAT_ProcessNewBAT
 *****************************************************************************/
 /*!
 *  \brief            Handles new BAT notification
 *
 *  \param[in]        payload - EMDS_BAT_ProcessNewBAT.
 *  \param[out]        app_bat_payload - filled with bouquet id, num of BAT services and bat change status
 *  \param[out]        notify - notification about process
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              BAT data is not populated in the database
 *
 *  \post             BAT data is  populated in the database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_BAT_ProcessNewBAT(
                        void *                          payload,
                        DBS_PL_APP_NEW_BAT_SUB_TABLE *  app_bat_payload,
                        bool *                          notify);

/******************************************************************************
 *  Function Name : DBS_SDT_ProcessNewSDT
 *****************************************************************************/
 /*!
 *  \brief            Handles new SDT notification
 *
 *  \param[in]        payload - ts_id, nw_id
 *  \param[out]        app_sdt_payload - ts_id, nw_id
 *  \param[out]        notify - notification about process
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              SDT data is not populated in the database
 *
 *  \post             SDT data is  populated in the database
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_SDT_ProcessNewSDT(
                            void *                          payload,
                            DBS_PL_APP_NEW_SDT_SUB_TABLE *  app_sdt_payload,
                            bool *                          notify);

/******************************************************************************
 *  Function Name : DBS_SDT_PopulateSDTData
 *****************************************************************************/
 /*!
 *  \brief            Populates SDT information
 *
 *  \param[in]        svc_info - ts_id, nw_id
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK - Request executed successfully.
 *                    STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              svc_info is empty
 *
 *  \post             svc_info is filled with SDT information
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_SDT_PopulateSDTData(
                            DBS_SERVICE_INFO * svc_info);

SYSTEM_STATUS DBS_SDT_GetServiceName(
                            DBS_SERVICE_INFO * svc_info);

/******************************************************************************
 *  Function Name : DBS_SDT_StoreSDTGenreData
 *****************************************************************************/
 /*!
 *  \brief            Populates SDT Genre information
 *
 *  \param[in]        svc_ref
 *                    pseudo_ch
 *
 *  \pre              Genre of particular SDT services are not present in db
 *
 *  \post             Genre of particular SDT services are present in db
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_SDT_StoreSDTGenreData(
                        SERVICE_REF     svc_ref,
                        uint16_t        pseudo_ch);

/******************************************************************************
 *  Function Name : DBS_FAV_UpdateDB
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_FAV_UpdateDB(void);

/******************************************************************************
 *  Function Name : DBS_FAV_CommitList
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_FAV_CommitList(
                    DBC_CLIENT_HANDLE           client_handle,
                    NVRAM_FAVORITE_CHANNEL *    fav_list);

/******************************************************************************
 *  Function Name : DBS_BLK_UpdateDB
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_BLK_UpdateDB(void);

/******************************************************************************
 *  Function Name : DBS_BLK_CommitList
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_BLK_CommitList(
                    DBC_CLIENT_HANDLE       client_handle,
                    NVRAM_BLOCKED_CHANNEL * blk_list);

/******************************************************************************
 *  Function Name : DBS_IsValidCMDCBouquetID
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
bool DBS_IsValidCMDCBouquetID(
                            uint16_t            active_bouquet_id,
                            uint16_t            payload_bouquet_id);

/******************************************************************************
 *  Function Name : DBS_ProcessCMDCServiceList
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_ProcessCMDCServiceList(
                        void *                          payload,
                        DBS_PL_APP_SVC_LIST_STATUS *    app_svc_list_status,
                        bool *                          notify);

/******************************************************************************
 *  Function Name : DBS_CMDC_PopulateServInfo
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_CMDC_PopulateServInfo(
                    DBS_SERVICE_INFO *  svc_info);

/******************************************************************************
 *  Function Name : DBS_InitAccess
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_InitAccess(void);

/******************************************************************************
 *  Function Name : DBS_AcquireDBAccess
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_AcquireDBAccess(
                    DBC_DB_ACCESS_TYPE  access_type);

/******************************************************************************
 *  Function Name : DBS_ReleaseDBAccess
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_ReleaseDBAccess(
                    DBC_DB_ACCESS_TYPE  access_type);

/******************************************************************************
 *  Function Name: DBS_PostEvent
 *****************************************************************************/
 /*!
 *  \brief            TODO
 *
 *  \param[in]        TODO
 *
 *  \return           Returns the status of the request as STATUS.
 *                    Possible values are
 *                    OK - Request executed successfully.
 *                    NOT_OK - Unknown error occurred.
 *
 *  \pre              TODO
 *
 *  \post             TODO
 *
 *****************************************************************************/
SYSTEM_STATUS DBS_PostEvent(
                    uint32_t            event,
                    const void *        payload,
                    uint32_t            payload_size);

SYSTEM_STATUS DBS_BAT_EnableAllEITScheduleInfo(void);

SYSTEM_STATUS DBS_BAT_DisableAllEITScheduleInfo(void);

SYSTEM_STATUS DBS_BAT_DisableEITScheduleInfo(uint8_t delivery_tag);

SYSTEM_STATUS DBS_BAT_ProcessNewEITREF(
                        void *                              payload,
                        DBS_PL_APP_NEW_EIT_REF_SUB_TABLE *  app_eitref_payload,
                        bool *                              notify);

SYSTEM_STATUS DBS_BAT_ProcessNewEITSCH(
                        void *                              payload,
                        DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE *  app_eitsch_payload,
                        bool *                              notify);

void DBS_BAT_ResetBatVersionNumber(void);

uint8_t DBS_FAV_GetDefaultUserId(uint16_t fav_index);
#endif /* _SERVICE_INTERNAL_H_ */

