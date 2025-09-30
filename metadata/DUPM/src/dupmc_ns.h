/*****************************************************************************
*  Copyright (c) 2015  : Cisco Systems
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
*  File Name         : dupmc_ns.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Implementation for handling updates from UPM server
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/


void DUPMC_UpdateNotificationCb(void *event_msg, uint32_t  msg_size,uint32_t prv_data);

STATUS DUPMC_HandleUpdateNotification(PL_DUPM_TASK_MSG *msg);

