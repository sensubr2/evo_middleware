/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "asm_debug.h"
#include "asm_mpl_internal.h"
#include "asm_mpl_vgv.h"
#include "asmlib_mpl_api.h"
#include "asm_common_internal.h"



/*****************************************************************************\
  \Variables
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID

static bool AsmMplVgvInitialized = false;

static ASMLIB_SUBSCRIPTION_STATUS AsmMplVgvSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

SYSTEM_STATUS ASM_MPL_VGV_Init(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_Init");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_0("Start");

    if(AsmMplVgvInitialized == false)
    {
       AsmMplVgvSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

       ASM_LOG_LOW_REPORT_1("Set SubscriptionStatus[%u]",AsmMplVgvSubscriptionStatus);

       AsmMplVgvInitialized = true;
    }

   ASM_LOG_FN_EXIT(status);

    return ASM_COMMON_STATUS_OK;
}

SYSTEM_STATUS ASM_MPL_VGV_Term(void)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_VGV_Term)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_STATUS_OK;
}

SYSTEM_STATUS ASMLIB_MPL_GetCurrentSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus)
{
   SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

   DIAG_DECLARE_FUNCTION("ASMLIB_MPL_GetCurrentSubscriptionStatus");
   ASM_LOG_FN_ENTRY();

   ASM_LOG_LOW_REPORT_0("Start");

   if(peSubscriptionStatus == NULL)
   {
      status = ASM_COMMON_STATUS_INVALID_PARAMS;
   }
   ASM_ERR_OK_GO(status);

   ASM_LOG_LOW_REPORT_1("Get SubscriptionStatus[%u]",AsmMplVgvSubscriptionStatus);

   *peSubscriptionStatus = AsmMplVgvSubscriptionStatus;

   ASM_LOG_FN_EXIT(status);

   ASM_EXIT_POINT
   return status;
}

SYSTEM_STATUS ASM_MPL_VGV_ReceiveMessage(ASM_EVENT_TYPE eEventType,
                                         const uint32_t* payload,
                                         uint32_t payload_size)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_ReceiveMessage");
    ASM_LOG_FN_ENTRY();

    switch (eEventType)
    {
    case E_ASM_EVENT_TYPE_SUBSCRIBER_INFO_UPDATE:
    case E_ASM_EVENT_TYPE_SUBSCRIBER_CONFIG_UPDATE:
        status = ASM_SendMessage(E_ASM_EVENT_TYPE_SUBSCRIPTION_STATUS_CHANGED,
                                 (void*)(&AsmMplVgvSubscriptionStatus),
                                 sizeof(AsmMplVgvSubscriptionStatus));
        break;
    default:
       break;
    }

   ASM_LOG_FN_EXIT(status);
   return status;
}

