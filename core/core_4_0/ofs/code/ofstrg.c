/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OfsTrg.c
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    OFS Trigger Functionality
*                      :
*
******************************************************************************
*
*
******************************************************************************/
#include <string.h>
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "apiofs.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apirtc.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#include "file.h"
#include "rtc.h"
#ifdef HTTPC_USED
  #include "httpcevt.h"
#endif
#include "ofs_int.h"
#include "dsm_ofs.h"
#include "coretask.h"

/****************************************************************************
 *
 *  Function Name : OfsActionAtvefTrigger
 *  Description   : Send Trigger Event to the application task
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void OfsActionAtvefTrigger(UBYTE *payload)
{
  OFS_SEND_CLIENT_EVENT send_event;

  send_event.send_event_type = EV_QUEUE;
  send_event.send_event.client_ev_queue = APP_EV_QUEUE;

  OfsSendEventToClient(&send_event, EV_OFS_ATVEF_TRIGGER, (void *)payload, sizeof(PL_OFS_ATVEF_TRIGGER));
}

/****************************************************************************
 *
 *  Function Name : OfsReadAtvefTriggerPayload
 *  Description   : Ofs function to call dsm interface function.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS OfsReadAtvefTriggerPayload(TAG tag,
                                  UBYTE *ptr,
                                  UBYTE ptr_len)
{
  STATUS status = ERROR;

  if(DSMReadDsmccAtvefTriggerPayload(tag, ptr, ptr_len) == DSM_OK)
  {
    status = OK;
  }

  return(status);
}

