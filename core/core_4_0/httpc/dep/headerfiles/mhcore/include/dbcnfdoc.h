/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  Provision Manager
*  File Name           :  dbcnfdoc.h
*  Author              :  Alex J
*  Originated          :  08/07/08
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef __DBCNFDOC__
#define __DBCNFDOC__

#ifdef ENABLE_CONFIG_DOC_SUPPORT

#define MAX_SERV_STR_LEN        (128) /* Length of the server name str */
#define MAX_PORT_STR_LEN        (6)   /* Length of the port str */
#define MAX_LOCALE_ID_LEN       (32)


typedef struct conf_doc_acq_param
{
    ULONG req_id;
    ULONG locale_id_len;                        /* This will be set with the Local-ID Length Information. */
    UBYTE locale_id[MAX_LOCALE_ID_LEN];         /* This will contain the local-id information */
    UBYTE server_name[MAX_SERV_STR_LEN];        /* This contains the domain name or IP-address  information */
    UBYTE server_port[MAX_PORT_STR_LEN];        /* OIG server port information. */
}DBMAN_CONFDOC_ACQ_PARAMS;

typedef struct dbman_confdoc_store
{
    MEMORY_TAG config_doc_tag;
    USHORT config_doc_length;
    UBYTE config_doc_version;
}DBMAN_CONFDOC_STORE;

STATUS DBMANConfigDocInit(void);
void ProcessSendConfigDocReq(void);
void ProcessNewConfigDoc(void *payload);
STATUS AcquireNewConfigDOC(void);
STATUS DBMANAcquireConfigDoc(void);

#endif /*CONFIG_DOC_USED*/
#endif /*__DBCNFDOC__*/
