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
 * Contains structures and defines used only in httpserver.
 */

#ifndef HTTPSERVER_INT_H
#define HTTPSERVER_INT_H

#include <string.h>
#include <system_common.h>
#include <systemutil_ctx.h>
#include <systemconfig.h>
#include <systemtime.h>
#include <memman_api.h>
#include <diag_log.h>
#include <httpserver_common.h>

/* Defines */
#define HTTPSERVER_COMPONENT_CONFIG_FILE_NAME  "httpserver.cfg"
#define HTTPSERVER_SYSTEMCOMMON_COMPONENT_CONFIG_FILE_NAME  "systemcommon.cfg"
#define HTTPSERVER_DIAG_NAME "HTTPSERVER"
#define LIGHTTPD_DIAG_NAME "LIGHTTPD"
#define HTTPSERVER_THREAD_NAME "HTTPSERVER"
/**/

/* Typedefs */
typedef void * (*thread_routine_t)(void *);
/**/


/* Functions declaration*/
SYSTEM_STATUS HTTPSERVER_Read_Config(void);

SYSTEM_STATUS HTTPSERVER_ReadLighttpdConfig(void);

SYSTEM_STATUS HTTPSERVER_Initialise_Memory(void);

SYSTEM_STATUS HTTPSERVER_Initialise_Traces(void);

SYSTEM_STATUS HTTPSERVER_Initialise_Thread(void);

#ifdef IP_SECURE_SOCKETS
SYSTEM_STATUS HTTPSERVER_Initialise_SSL(void);
#endif

SYSTEM_STATUS HTTPSERVER_Initialise_Context(void);

SYSTEM_STATUS HTTPSERVER_Initialise_Time(void);

SYSTEM_STATUS HTTPSERVER_Initialise_ITC(void);

SYSTEM_STATUS HTTPSERVER_Initialise_Dlist(void);

SYSTEM_STATUS HTTPSERVER_Initialise_MD5(void);

SYSTEM_STATUS HTTPSERVER_Initialise_Lighttpd(void);

SYSTEM_STATUS HTTPSERVER_Terminate_Memory(void);

SYSTEM_STATUS HTTPSERVER_Terminate_Traces(void);

SYSTEM_STATUS HTTPSERVER_Terminate_Thread(void);

#ifdef IP_SECURE_SOCKETS
SYSTEM_STATUS HTTPSERVER_Terminate_SSL(void);
#endif

SYSTEM_STATUS HTTPSERVER_Terminate_Context(void);

SYSTEM_STATUS HTTPSERVER_Terminate_Time(void);

SYSTEM_STATUS HTTPSERVER_Terminate_ITC(void);

SYSTEM_STATUS HTTPSERVER_Terminate_Dlist(void);

SYSTEM_STATUS HTTPSERVER_Terminate_MD5(void);

SYSTEM_STATUS HTTPSERVER_Terminate_Lighttpd(void);

int HTTPSERVER_CTX_printMsg (char *msg);

int HTTPSERVER_CTX_printErr (char *msg);

int32_t HTTPSERVER_FindMatchingHost(const void *data,
                                    const void *key);

bool HTTPSERVER_Compare_Uri(const char *uri_data,
                            const char *uri_key);

#ifdef HTTPSERVER_DEBUG
void SU_DLIST_Dump_PbagListContent(SYSTEMUTIL_DLIST_List_t list,
                                   SYSTEMUTIL_DLIST_ListNode_t lnode,
                                   void *context);
#endif

SYSTEM_STATUS HTTPSERVER_Check_StatusCode(int32_t http_status,
                                          bool * isValidCode);
/**/

#endif /* HTTPSERVER_INT_H */
