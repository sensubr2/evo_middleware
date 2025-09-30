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
*  File Name         : dupmc_ns.c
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
#include <stdint.h>
#include <string.h>
#include "system_common.h"
#include "systemalarm.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemutil_json.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemitc_api.h"
#include "http_api_async.h"
#include "memman.h"
#include "type.h"
#include "tms_msg_target_ids.h"
#include "ns.h"
#include "apitype.h"
#include "apiprov.h"
#include "netutils.h"
#include "dupm_api.h"
#include "dupm_task.h"
#include "dupm_int.h"
#include "dupmc_ns.h"
/*For debugs*/
#include "coredbg.h"
#include "apixdbg.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

typedef struct _pl_dupmc_update_notification_msg_
{
    void *event_msg;
    ULONG msg_size;
    ULONG prv_data;
}PL_DUPMC_UPDATE_NOTIFICATION_MSG;

void DUPMC_UpdateNotificationCb(void *event_msg,uint32_t msg_size,uint32_t prv_data)
{
    PL_DUPMC_UPDATE_NOTIFICATION_MSG *pl_update_msg = NULL;
    PL_DUPM_TASK_MSG msg;
    SYSTEM_STATUS status;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_UpdateNotificationCb","Entry"));

    if((event_msg != NULL) && (msg_size > 0))
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_UpdateNotificationCb","Received message of size: %d",msg_size));
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_UpdateNotificationCb","Received message : %*s",msg_size,event_msg));

        /*Allocate memory for payload*/
        pl_update_msg = (PL_DUPMC_UPDATE_NOTIFICATION_MSG *)DUPMC_MALLOC(sizeof(PL_DUPMC_UPDATE_NOTIFICATION_MSG));
        if(pl_update_msg != NULL)
        {
            /*Allocate the memory for storing the event msg*/
            pl_update_msg->event_msg = (void *)DUPMC_MALLOC(msg_size);
            if(pl_update_msg->event_msg)
            {
                memcpy(pl_update_msg->event_msg,event_msg,msg_size);
                pl_update_msg->msg_size = msg_size;
                pl_update_msg->prv_data = prv_data;

                /*Post the message to DUPM task*/
                msg.event = DUPM_EV_HANDLE_UPDATE_NOTIFICATION;
                msg.payload = &pl_update_msg;

                status = DUPM_PostEvent(&msg);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    /*Message posting has failed. So free the payload and event message memory*/
                    DUPMC_FREE(pl_update_msg->event_msg);
                    DUPMC_FREE(pl_update_msg);
                }
            }
            else
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_UpdateNotificationCb","Memory not allocated for payload event msg"));
                DUPMC_FREE(pl_update_msg);
            }
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_UpdateNotificationCb","Memory not allocated for payload"));
        }
    }
}


STATUS DUPMC_HandleUpdateNotification(PL_DUPM_TASK_MSG *msg)
{

}

