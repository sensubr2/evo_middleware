/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :
*  File Name           :    oct_nq.h
*  Author              :    Chris Power
*  Creation Date       :    04/11/02
*
*  Description         :    This file contains Out-of-Band enquiry prototypes
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0.1.0  $$Author:   natarajanb  $$Date:   Apr 24 2007 11:46:08  $
*
******************************************************************************/
/* Newly Added  from CORE 3.1 */

#ifndef __OCT_NQ_H__
#define __OCT_NQ_H__

#define MAX_PATH_LENGTH                 (60)

#ifdef OCT_MAX_REDUNDANT_SERVERS
#define MAX_REDUNDANT_SERVERS   OCT_MAX_REDUNDANT_SERVERS
#else
#define MAX_REDUNDANT_SERVERS           (8)
#endif

/* Note : The below mentioned protocl values are according to the
   OCT spec .Should not be modified */
#define OIG_SERVER_PROTOCOL             (1)
#define SRM_SERVER_PROTOCOL             (2)
#define CAMC_SERVER_PROTOCOL            (3)
#define ICHANNEL_SERVER_PROTOCOL        (4)
#define PASFE_SERVER_PROTOCOL           (5)
#define OQTP_SERVER_PROTOCOL            (6)
#define SW_DOWNLOAD_SERVER_PROTOCOL     (7)
#define RESOURCE_SERVER_PROTOCOL        (8)
#define SCGW_SERVER_PROTOCOL            (9)
#define VCPWS_SERVER_PROTOCOL           (10) /*Protocol used for communicating with VCPWS server*/
#define SNTP_SERVER_PROTOCOL            (15)
#define HTTP_SERVER_PROTOCOL            (16) /* Protocol used for EPG dispatch URL in Huawei VOD system */
#define TSTV_SERVER_PROTOCOL            (19) /* Protocol used for TSTV dispatch URL in Huawei TSTV  */
#define SAC_SCGW_SERVER_PROTOCOL        (25) /* Protocol used for communicating with Secure Gateway with SAC. */
#define CLEAR_SCGW_SERVER_PROTOCOL      (26) /* Protocol used for communicating with Secure Gateway without SAC i.e. clear. */
#define ACS_SERVER_PROTOCOL             (30) /*Protocol used for communicating with ACS Server of Panorama */
#define TMS_SERVER_PROTOCOL             (31) /*Protocol used for communicating with TMS Server of Panorama */
#define CONNECTION_MANAGER_SERVER_PROTOCOL            (32) /*Protocol used for communicating with Connection Manager Server of Panorama*/
#define UPM_SERVER_PROTOCOL             (33) /*Protocol used for communicating with UPM server */
#define CSR_SERVER_PROTOCOL             (34)


#define CMDC_SERVER_PROTOCOL            (0xFFFF) /* CQ1112522 . CMDC Server Protocol - Unknown at the Moment */

#define UNKNOWN_SERVER_PROTOCOL         (0xFFFF)

#define MAX_DOMAIN_NAME_LENGTH          (60)  /* including null-termination */
#define MAX_ROOT_PATH_LEN               (30)

#define OOB_CFG_EMM_INSTANCE_LENGTH     (6)

#define MAX_ON_DEMAND_SI_RESPONSE_SIZE  (511)

/* forward declarations for structure */
struct data_server;
struct server_config;

typedef struct data_server_class
{
    STATUS (*Initialise)(struct data_server *self);
    void (*SetServer)(struct data_server *self, UBYTE protocol, ULONG timeout, ULONG retries, UBYTE *p_name, USHORT name_length);
    STATUS (*GetServer)(struct data_server *self, UBYTE instance, struct server_config *p_server_config);
    STATUS (*GetDataFile)(struct data_server *self, UBYTE *name, BOOLEAN binary_file, UBYTE *p_data, USHORT *data_length);
    STATUS (*PingServers)(struct data_server *self);
    STATUS (*Access)(struct data_server *self, UBYTE timeout);
    void (*Release)(struct data_server *self);
}DATA_SERVER_CLASS;

typedef enum
{
    OCT_SERVER_OK = 0,
    OCT_SERVER_DOWN,
    OCT_SERVER_NOT_CONFIGURED
}OCT_SERVER_STATE;

typedef enum
{
    OCT_SERVER_STATUS,
    OCT_SERVER_ACCESS_TIME
}OCT_SERVER_ACCESS_INFO;

typedef struct _si_server
{
    TAG tag;
    ULONG group;
    OCT_SERVER_STATE state;
    UBYTE  request_count;
    USHORT port;
    ULONG  timeout;
    ULONG  retries;
    UBYTE  protocol;
    NDS_TIME last_access_time;
    BOOLEAN last_accessed;
}SI_SERVER;

typedef struct server_config
{
    ULONG  group;
    USHORT port;
    UBYTE  path[MAX_PATH_LENGTH];
    ULONG  timeout;
    ULONG  retries;
    UBYTE  protocol;
    OCT_SERVER_STATE state;
    NDS_TIME last_access_time;
} SERVER_CONFIG;

typedef struct data_server
{
    const struct data_server_class *const class;
    OS_EVENT *sem;
    SI_SERVER servers[MAX_REDUNDANT_SERVERS];
    USHORT active_server;
}DATA_SERVER;

extern DATA_SERVER oig_server;

#define OCT_DBM_TIMEOUT  (0)    /* DBM context timeout */
#define OCT_APP_TIMEOUT  (0)    /* application context timeout */
#define OCT_HTTP_TIMEOUT  (0)     /* ping timeout in HTTPC task */

/* event payload for ping service */
typedef struct _ping_request
{
    UBYTE server_id;
    UBYTE count;
}PING_REQUEST;

typedef struct _map_async_dns_handles_
{
    ULONG oct_handle;
    ULONG async_dns_handle;
}MAP_ASYNC_DNS_HANDLES;

void DVBSI_UpdateActiveServerInstance(UBYTE act_ser_ins, USHORT protocol);
void DVBSI_UpdateServerAccessInfo(UBYTE protocol, OCT_SERVER_ACCESS_INFO update_type, void *server_status, void *server_addr);
extern void InitialiseOCTServerInfo(void);
extern void OCT_NewVersion(void);
extern void OCT_ResolveSrvNames(void);
extern STATUS DVBSI_GetServerConfig(UBYTE instance, SERVER_CONFIG *server_config);
extern STATUS DVBSI_GetServerConfigByProtocol(UBYTE protocol, SERVER_CONFIG *server_config);
extern STATUS DVBSI_GetServerRootPath(UBYTE *server_name, UBYTE *server_root_path);
extern STATUS DVBSI_GetServerDomainName(UBYTE *server_name, UBYTE *server_domain_name);
extern STATUS GetOCTServerInformation(PRIV_PROV_INFO_TYPE servtype, void *prov_info, UBYTE *last_used_instance);

/* CQ989672-HEP Implementation */
#ifdef OCT_USED
void CORE_GetSecureGatewayAddr(BOOLEAN *info_available, UBYTE *SGWAddr);
#endif


#endif /* __OIG_NQ_H__ */

