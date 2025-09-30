/*
Copyright (c) {company} Limited 2012
 
P R O P R I E T A R Y & C O N F I D E N T I A L
 
The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
{company} Limited and may not be used except in accordance with the terms
of the licence that you have entered into with {company} Limited.
Use of this material without an express licence from {company} Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*
 * Contains structures and defines to be used in both dhcp wrapper and isc dhcp.
 */

#ifndef DHCP_COMMON_H
#define DHCP_COMMON_H

#include <string.h>
#include <system_common.h>
#include <memman_api.h>
#include <dhcp_api.h>
#include <systemutil_dlist.h>
#include <systemutil_thread.h>
#include <semaphore.h>

#define DHCP_HASH_LEN              16U
#define DHCP_MAGIC_IS_VALID        0xABABABAB
#define DHCP_MAGIC_IS_INVALID      0xBABAAAAA

#define DHCP_OFILTER_MAX           10U

#define DHCP_GET_OPTION_TIMEOUT     5U

#define DHCP_EVENT_GET_CHANGED_PARAM_NB( event , event_changed_param_nb ) \
    do { \
        if (AF_INET == event.family) \
        { \
            event_changed_param_nb = event.data.leasev4.changedParamNb; \
        } \
        else if (AF_INET6 == event.family) \
        { \
            event_changed_param_nb = event.data.leasev6.changedParamNb; \
        } \
        else \
        { \
            /* Nothinf to do: No possible. */ \
        } \
    } while(0)

#define DHCP_EVENT_GET_CHANGED_PARAM( event , event_changed_param ) \
    do { \
        if (AF_INET == event.family) \
        { \
            event_changed_param = event.data.leasev4.changedParam; \
        } \
        else if (AF_INET6 == event.family) \
        { \
            event_changed_param = event.data.leasev6.changedParam; \
        } \
        else \
        { \
            /* Nothinf to do: No possible. */ \
        } \
    } while(0)

/*!
 * @typedef #DHCP_Config_t
 * @brief
 *        Configuration structure to handle configs.
 */
typedef struct _DHCP_Config_t
{
    /* Memory */
    uint32_t memory_pool_flags;
    char memory_pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t memory_pool_size;

    /* Threads */
    char dispatch_thread_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    char sysinit_thread_name[MEMMAN_API_MAX_POOL_NAME_LEN];

    /* ISC DHCP */
    uint32_t timeout;
    uint32_t select_interval;
    uint32_t reboot_timeout;
    uint32_t retry_interval;
    uint32_t backoff_cutoff;
    uint32_t initial_interval;
    uint32_t requested_lease;
    uint32_t initial_delay;

    /* DHCP wrapper*/
    uint32_t getoption_timeout;


} DHCP_Config_t;

/*!
 * @typedef #DHCP_Config_t
 * @brief
 *        Configuration structure to handle configs.
 */
typedef struct _DHCP_Option_t
{
    uint8_t          option_code;
    uint8_t          Index;
    uint8_t        * option_content;
    uint32_t         maxSize;
    uint32_t       * nbRequestedBytes;
    SYSTEM_STATUS  * errorStatus;
    sem_t          * getoption_sem;

} DHCP_Option_t;


typedef struct _DHCP_params_container_t
{
    DHCP_InterfaceConfig_t  * if_config;
    DHCP_Option_t        * option;
    void                 * client_config;
    char                      if_name[IF_NAMESIZE];
    int                    family;
    int                    stateless;

} DHCP_params_container_t;

/* struct for filtering dhcp option in offer message at client level*/
typedef struct _DHCP_option_filter_t
{
    DHCP_ClientOptions_t  options[DHCP_OFILTER_MAX];
    char            if_name[IF_NAMESIZE];
    int             family;
    bool            enabled;
    bool            match;
    uint8_t         nb_elem;
    void           *ip; /* Interface_info */

} DHCP_option_filter_t;

/* struct for cb and user data*/
typedef struct _DHCP_cb_usrdata_t
{
    char            if_name[IF_NAMESIZE];
    int             family;

    DHCP_NotifyCb   usrCb;
    void           *usrdata;
    bool            notifRequired;

    sem_t           release_sem;

} DHCP_cb_usrdata_t;

/* externs */
extern DHCP_Config_t g_dhcp_config;
extern SYSTEMUTIL_CTX_Context g_DHCP_context;
extern SYSTEMUTIL_DLIST_List_t g_If_Conf_List;
extern SYSTEMUTIL_DLIST_List_t g_ofilter_List;
extern SYSTEMUTIL_DLIST_List_t g_cb_usrdata_List;

extern int dispatch_read_fd;
extern int dispatch_write_fd;
/**/

#endif /* DHCP_COMMON_H */
