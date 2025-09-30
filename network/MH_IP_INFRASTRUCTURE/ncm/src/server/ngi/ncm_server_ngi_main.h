#ifndef _NCM_SERVER_NGI_MAIN_H_
#define _NCM_SERVER_NGI_MAIN_H_
/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */


/**************************/
/*        Include         */
/**************************/

#include <nds/ngi_common.h>
#include <nds/ngi_cablelink.h>          /* For NGICableLinkVTable_v1 */
#include <nds/ngi_wanipconnection.h>    /* For NGIWANIPConnectionVTable_v1 */
#include <nds/ngi_lanhost.h>            /* For NGILANHostVTable_v1 */
#include <nds/ngi_wifi.h>

#include <ncm.h>
#include <ncm_types.h>
#include <ncm_server_memory.h>
#include <ncm_server_scheduler.h>


/* Remove this define as soon Samsung delivered its NGI Wifi V2 version. */
/*#define NCM_NGI_HELPER_WIFI_V1*/

/***************************************************************************
 *          Structures
 ***************************************************************************/

/*!< @brief  This structure contains a NGI LAN Host context.
 * This is needed to keep status polling info, as NGI doesn't
 * generate events for LAN Host.
 */
typedef struct
{
#ifdef NCM_NGI_HELPER_LANHOST_DRAFT
    NGIHNClientStatus               hn_client_status;
    NGIHNClientStatus               hn_client_search_status;

    ncm_server_scheduler_alarm_id   hn_client_alarm_id;
    ncm_server_scheduler_alarm_id   hn_client_search_alarm_id;
#else
    NGIDHCPAlgStatus                dhcp_alg_status;
    NGIDHCPAlgStatus                dhcp_alg_search_status;

    ncm_server_scheduler_alarm_id   dhcp_alg_alarm_id;
    ncm_server_scheduler_alarm_id   dhcp_alg_search_alarm_id;
#endif
} ncm_ngi_interface_lanhost_ctx_t;


typedef struct
{
    uint32_t                            numScanResultCache;
    NCM_Wifi_ScanInfo_t               * scanResultCache;    /*<! @brief  Cached scanned info. */
} ncm_ngi_interface_wifi_ctx_t;


typedef struct
{
    NGIDevice                       dev;        /*!< @brief  NGI device associated to this interface. */
    uint32_t                        services_init_flags;    /*!< @brief  Bit field to indicate which NGI services
                                                             *  have been initialized on this interface.
                                                             *  We want to track this locally in case we disconnected
                                                             *  from the NGI, or if no all needed services have been initiated
                                                             *  when we destroy the interface. */
    ncm_ngi_interface_lanhost_ctx_t lanhost;    /*!< @brief  NGI LAN Host context for this interface. */
    ncm_ngi_interface_wifi_ctx_t    wifi;       /*!< @brief  NGI Wifi context for this interface. */
} ncm_ngi_interface_ctx;



typedef struct
{
    bool    is_initialised;
    bool    is_connected;
    bool    is_devices_retrieved;
    bool    is_events_initialised;

    ncm_server_scheduler_alarm_id   link_alarm_id;

    /* Services virtual tables. */
    NGICableLinkVTable_v1       cablelink;
    NGIWANIPConnectionVTable_v1 wanip;
    NGILANHostVTable_v1         lanhost;
#ifndef NCM_NGI_HELPER_WIFI_V1
    NGIWifiConfiguration_v2     wifi;
#else
    NGIWifiConfiguration_v1     wifi;
#endif

    /* Services initialization flags. */
    bool    is_cablelink_initialized;
    bool    is_wanip_initialized;
    bool    is_lanhost_initialized;
    bool    is_wifi_initialized;

    /* Services events queues. */
    int     wanip_event_fd;
    int     wifi_event_fd;

} NCM_NGI_Context;



/***************************************************************************
 *          Global variables
 ***************************************************************************/

extern NCM_NGI_Context g_ngi_ctx;


/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_NGI_GET_INTERFACE_CTX(interface)  ((ncm_ngi_interface_ctx *)(interface->ctx))
#define NCM_NGI_GET_DEV(interface)          (&(NCM_NGI_GET_INTERFACE_CTX(interface)->dev))
#define NCM_NGI_GET_LANHOST_CTX(interface)  (&(NCM_NGI_GET_INTERFACE_CTX(interface)->lanhost))
#define NCM_NGI_GET_WIFI_CTX(interface)     (&(NCM_NGI_GET_INTERFACE_CTX(interface)->wifi))

/*! @brief  Retrieve the NGI device from the NCM interface. A log is printed in case of error. */
#define NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface)                            \
    do {                                                                        \
        l_dev = NCM_NGI_GET_DEV(interface);                                     \
        if (NULL == l_dev)                                                      \
        {                                                                       \
            NCM_LOG_ERROR(("No NGI device context for the interface \"%s\".",   \
                        interface->Name));                                      \
            l_status = NCM_STATUS_NO_INTERFACE;                                 \
            goto Error;                                                         \
        }                                                                       \
    } while (0)


/* Macros definitions to check whether an NGI service has been initiated on an interface. */
#define NCM_NGI_INTERFACE_CABLELINK_SERVICE_INIT_FLAG   (0x00000001U)
#define NCM_NGI_INTERFACE_WANIP_SERVICE_INIT_FLAG       (0x00000002U)
#define NCM_NGI_INTERFACE_LANHOST_SERVICE_INIT_FLAG     (0x00000004U)
#define NCM_NGI_INTERFACE_WIFI_SERVICE_INIT_FLAG        (0x00000008U)

#define NCM_NGI_BITFIELD_HAS_BIT_SET(bitfield, mask)  NCM_COMMON_BITFIELD_HAS_BIT_SET(bitfield, mask)

#define NCM_NGI_INTERFACE_HAS_CABLELINK_SERVICE(interface) (NCM_NGI_BITFIELD_HAS_BIT_SET(   \
                                                            (NCM_NGI_GET_INTERFACE_CTX(interface))->services_init_flags, \
                                                            NCM_NGI_INTERFACE_CABLELINK_SERVICE_INIT_FLAG))

#define NCM_NGI_INTERFACE_HAS_WANIP_SERVICE(interface)    (NCM_NGI_BITFIELD_HAS_BIT_SET(   \
                                                            (NCM_NGI_GET_INTERFACE_CTX(interface))->services_init_flags, \
                                                            NCM_NGI_INTERFACE_WANIP_SERVICE_INIT_FLAG))

#define NCM_NGI_INTERFACE_HAS_LANHOST_SERVICE(interface)  (NCM_NGI_BITFIELD_HAS_BIT_SET(   \
                                                            (NCM_NGI_GET_INTERFACE_CTX(interface))->services_init_flags, \
                                                            NCM_NGI_INTERFACE_LANHOST_SERVICE_INIT_FLAG))

#define NCM_NGI_INTERFACE_HAS_WIFI_SERVICE(interface)     (NCM_NGI_BITFIELD_HAS_BIT_SET(   \
                                                            (NCM_NGI_GET_INTERFACE_CTX(interface))->services_init_flags, \
                                                            NCM_NGI_INTERFACE_WIFI_SERVICE_INIT_FLAG))

/* Macros definitions to set an indicator when a NGI service has been initiated on an interface. */
#define NCM_NGI_INTERFACE_SET_CABLELINK_SERVICE(interface) ((NCM_NGI_GET_INTERFACE_CTX(interface))->services_init_flags \
                                                            |= NCM_NGI_INTERFACE_CABLELINK_SERVICE_INIT_FLAG)

#define NCM_NGI_INTERFACE_SET_WANIP_SERVICE(interface)    ((NCM_NGI_GET_INTERFACE_CTX(interface))->services_init_flags \
                                                            |= NCM_NGI_INTERFACE_WANIP_SERVICE_INIT_FLAG)

#define NCM_NGI_INTERFACE_SET_LANHOST_SERVICE(interface)  ((NCM_NGI_GET_INTERFACE_CTX(interface))->services_init_flags \
                                                            |= NCM_NGI_INTERFACE_LANHOST_SERVICE_INIT_FLAG)

#define NCM_NGI_INTERFACE_SET_WIFI_SERVICE(interface)     ((NCM_NGI_GET_INTERFACE_CTX(interface))->services_init_flags \
                                                            |= NCM_NGI_INTERFACE_WIFI_SERVICE_INIT_FLAG)


/*! @brief  Call the exception callback corresponding to NGI error. */
#define NCM_NGI_CATCH_ERROR( ngi_status )                \
    do{ if (NGI_STATUS_CONNECTION_ERROR == ngi_status)          \
        {   ncm_server_main_connection_error_exception_cb(); }  \
    } while (0)


/***************************************************************************
 *          Functions
 ***************************************************************************/

/*! @brief  Exception callback for NGI connection errors. */
void ncm_server_main_connection_error_exception_cb(void);


SYSTEM_STATUS ncm_server_ngi_init(uint32_t priority);

SYSTEM_STATUS ncm_server_ngi_term(void);


SYSTEM_STATUS ncm_server_ngi_interface_ctx_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance);

SYSTEM_STATUS ncm_server_ngi_interface_ctx_allocator_destroy(void);

#endif /* _NCM_SERVER_NGI_MAIN_H_ */
