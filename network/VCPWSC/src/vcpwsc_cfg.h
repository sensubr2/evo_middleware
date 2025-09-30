/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : VCPWS Client
*  File Name         : vcpwsc_cfg.h
*  Author            : Loganathan Ramdass
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _VCPWSC_CFG_H_
#define _VCPWSC_CFG_H_

#include "type.h"

#include "vcpwsc_api.h"


#define VCPWSC_CONFIG_FILE                           ("vcpwsc.cfg")

/*Defines*/
#define VCPWSC_MAX_CONFIG_BUFFER_LENGTH              (11)
#define VCPWSC_MAX_CONFIG_HOSTNAME_LENGTH            (20)
#define VCPWSC_MEM_POOL_NAME                         "VCPWSC_MEM"

#define DEFAULT_VCPWSC_MEM_POOL_SIZE                 (12288)/* 12 kB */
#define DEFAULT_VCPWSC_TASK_NAME                     ("VCPWSC_TSK")
#define DEFAULT_VCPWSC_REQUEST_TIMEOUT               (10)
#define DEFAULT_VCPWSC_RESPONSE_TIMEOUT_CLIENT       (10)
#define DEFAULT_VCPWSC_SESSION_INACTIVITY_TIMEOUT    (50)
#define DEFAULT_VCPWSC_API_VERSION_ID                (VCPWSC_API_VERSION_ID_1_0)

typedef struct vcpwsc_configurations
{
    ULONG   mem_pool_size;
    ULONG   request_timeout;
    ULONG   response_timeout_client;
    ULONG   inactivity_timeout;
    ULONG   api_version_id;
    UBYTE   task_name[VCPWSC_MAX_CONFIG_BUFFER_LENGTH];
    UBYTE   host_name[VCPWSC_MAX_CONFIG_HOSTNAME_LENGTH+1];
} VCPWSC_CONFIGURATIONS;

SYSTEM_STATUS VCPWSC_ConfigInit(void);

SYSTEM_STATUS VCPWSC_ConfigTerm(void);

extern VCPWSC_CONFIGURATIONS g_vcpwsc_configurations;
#endif /* !_VCPWSC_CFG_H_ */

