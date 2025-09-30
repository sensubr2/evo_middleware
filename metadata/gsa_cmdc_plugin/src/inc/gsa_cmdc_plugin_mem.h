/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name              : GSA CMDC Plugin
*  Task/Module Name    : Internal prototypes
*  File Name                   :
*  Author                        : Dilip Kumar
*  Originated                  :
*
*  Description                 :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _GSA_CMDC_PLUGIN_MEM_H_
#define _GSA_CMDC_PLUGIN_MEM_H_

GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MemInit(void);
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MemTerm(void);

void *GSA_CMDC_Plugin_Malloc(uint32_t size);
void GSA_CMDC_Plugin_Free(void *ptr);
SYSTEM_STATUS GSA_CMDC_Plugin_SYSTEMUTIL_CTX_Free(void *ptr);

#endif /* _GSA_CMDC_PLUGIN_MEM_H_ */

