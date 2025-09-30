/*
   Copyright (c) {company} Limited 2005-2010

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
 * Contains structures, defines and declaration of functions that does not contains iscdhcp structures
 *  or functions but only internal dhcp functions.
 */

#ifndef DHCP_INT_H
#define DHCP_INT_H

#include <string.h>
#include <system_common.h>
#include <systemutil_ctx.h>
#include <systemconfig.h>
#include <systemtime.h>
#include <memman_api.h>
#include <diag_log.h>
#include <dhcp_common.h>

/* Defines */
#define DHCP_COMPONENT_CONFIG_FILE_NAME  "dhcp.cfg"
#define DHCP_DIAG_NAME "DHCP"
#define ISCDHCP_DIAG_NAME "ISCDHCP"

#ifndef _PATH_DHCLIENT_SERVICE
#define _PATH_DHCLIENT_SERVICE  "/fifo/dhclient.service"
#endif
/**/

/* Typedefs */
typedef void * (*dhcp_thread_routine_t)(void *);
/**/

/* Externs */
extern DIAG_LOG_uiSegmentId_t g_DHCP_diag_seg;
extern MEMMAN_API_MemoryPoolHandle * g_DHCP_mem_pool;
extern int32_t g_StepLevelApiInitialised;
extern SYSTEMUTIL_THR_Mutex_t apiToken;
extern DHCP_NotifyCb g_dhcp_notify_cb;
extern void * g_dhcp_userData;
/**/

/* Macros */
#define DHCP_DIAG_LOG_FN_ENTRY(msg)   DIAG_DECLARE_FUNCTION(msg); do{DIAG_LOG_FN_ENTRY(g_DHCP_diag_seg);}while(0)
#define DHCP_DIAG_LOG_FN_EXIT(value)  do{DIAG_LOG_FN_EXIT(g_DHCP_diag_seg, value);}while(0)
#define DHCP_DIAG_LOG_PARAMS(msg)     do{DIAG_LOG_PARAMS(g_DHCP_diag_seg, msg);}while(0)
#define DHCP_DIAG_LOG_RETURN(msg)     do{DIAG_LOG_RETURN(g_DHCP_diag_seg, msg);}while(0)
#define DHCP_DIAG_LOG_INFO(msg)       do{DIAG_LOG_INFO(g_DHCP_diag_seg, msg);}while(0)
#define DHCP_DIAG_LOG_EVENT(msg)      do{DIAG_LOG_EVENT(g_DHCP_diag_seg, msg);}while(0)
#define DHCP_DIAG_LOG_WARN(msg)       do{DIAG_LOG_WARN(g_DHCP_diag_seg, msg);}while(0)
#define DHCP_DIAG_LOG_ERROR(msg)      do{DIAG_LOG_ERROR(g_DHCP_diag_seg, msg);}while(0)
#define DHCP_DIAG_LOG_FATAL(msg)      do{DIAG_LOG_FATAL(g_DHCP_diag_seg, msg);}while(0)
/**/

/* Functions declaration*/
SYSTEM_STATUS DHCP_Read_Config(void);

SYSTEM_STATUS DHCP_Initialise_Memory(void);

SYSTEM_STATUS DHCP_Initialise_Traces(void);

SYSTEM_STATUS DHCP_Initialise_Thread(void);

SYSTEM_STATUS DHCP_Initialise_Context(void);

SYSTEM_STATUS DHCP_Initialise_Time(void);

SYSTEM_STATUS DHCP_Initialise_Dlist(void);

SYSTEM_STATUS DHCP_Initialise_MD5(void);

SYSTEM_STATUS DHCP_Terminate_Memory(void);

SYSTEM_STATUS DHCP_Terminate_Traces(void);

SYSTEM_STATUS DHCP_Terminate_Thread(void);

SYSTEM_STATUS DHCP_Terminate_Context(void);

SYSTEM_STATUS DHCP_Terminate_Time(void);

SYSTEM_STATUS DHCP_Terminate_Dlist(void);

SYSTEM_STATUS DHCP_Terminate_MD5(void);

SYSTEM_STATUS DHCP_Initialise_Iscdhcp(void);

SYSTEM_STATUS DHCP_Terminate_Iscdhcp(void);

SYSTEM_STATUS DHCP_First_Level_Init(void);

SYSTEM_STATUS DHCP_Second_Level_Init(void);

void * DHCP_CTX_malloc (uint32_t size);

SYSTEM_STATUS DHCP_CTX_free (void * ptr);

int DHCP_CTX_printMsg (char *msg);

int DHCP_CTX_printErr (char *msg);

SYSTEM_STATUS DHCP_filter_set(  const char         interfaceName[IF_NAMESIZE],
                                DHCP_OptionCodes_e optionCode,
                                const uint8_t     *filterValue,
                                uint8_t            length,
                                int                family);

SYSTEM_STATUS DHCP_filter_unset(const char interfaceName[IF_NAMESIZE],
                                int        family);

int DHCP_add_ofilter(const DHCP_option_filter_t * ofilter_to_add);

int DHCP_remove_ofilter(const DHCP_option_filter_t * ofilter_to_remove,
                        DHCP_option_filter_t      ** ofilter_found);

int DHCP_lookup_ofilter(const DHCP_option_filter_t * ofilter_to_look,
                        DHCP_option_filter_t      ** ofilter_found);

int DHCP_create_ofilter(const char              if_name[IF_NAMESIZE],
                        int                     family,
                        DHCP_option_filter_t ** ofilter_ret);

int DHCP_destroy_ofilter(DHCP_option_filter_t ** ofilter_to_destroy);

SYSTEM_STATUS DHCP_Find_or_createAndAdd_cb_usrdata( const char           ifName[IF_NAMESIZE],
                                                    int                  family,
                                                    DHCP_NotifyCb        dhcpNotifyCb,
                                                    void               * userContext,
                                                    bool                 notifRequired,
                                                    DHCP_cb_usrdata_t ** cbUsrDataRet);

SYSTEM_STATUS DHCP_Find_and_lock_cb_usrdata(
        const char           ifName[IF_NAMESIZE],
        int                  family,
        DHCP_cb_usrdata_t ** cbUsrDataRet);

SYSTEM_STATUS DHCP_Unlock_cb_usrdata(DHCP_cb_usrdata_t * cbUsrDataRet);

SYSTEM_STATUS DHCP_Remove_and_destroy_cb_usrdata(DHCP_cb_usrdata_t ** cb_usrdata_to_remove);

int DHCP_destroy_if_config(DHCP_InterfaceConfig_t ** if_config_to_destroy);

/**/

#endif /* DHCP_INT_H */
