/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : UPM(User Profile Manager)
*  File Name         : dupm_cmdc_agent.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

SYSTEM_STATUS DUPM_InitCMDC(void);

void DUPM_TermCMDC(void);

STATUS DUPM_SendRequestToCMDC(DUPM_API_PROPERTY_INFO *prop_info,DUPM_API_HANDLE request_handle);

STATUS DUPMC_HandleCMDCResponse(PL_DUPM_TASK_MSG *msg);

STATUS DUPM_HandleSmartCardInfo(DUPM_API_PARAM_SMART_CARD_INFO *dupm_sc_info);

