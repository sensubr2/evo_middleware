#include <stdio.h>
#include "xtvser_common.h"
#include "alarm.h"
#include "gms_common.h"

XULONG holding_thread = (XULONG) -1; 
XTIME acquisition_time  ; 
#define E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_START XNOTIFY_TYPE_XUTILS_RANGE_START+60
#define E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_END XNOTIFY_TYPE_XUTILS_RANGE_START+79
XSTATUS XUTIL_SendMessage(XMSG *pMsg);
XSTATUS XUTIL_ReceiveMessage(XMSG *pMSG, XBOOL *pIsHandled) ;



XSTATUS XUTIL_SendMessage(XMSG *pMsg)
{
  GMS_SendMessage(pMsg);
  return X_OK; 
}

XSTATUS XUTIL_ReceiveMessage(XMSG *pMSG, XBOOL *pIsHandled) 
{
  if ((pMSG->XTYPE >= E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_START) &&
      (pMSG->XTYPE <= E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_END )) {
    printf ("XUTIL_ReceiveMessage Send message to alarm\n"); 
    ALARM_ReceiveMessage(pMSG);
    *pIsHandled = XTRUE ; 
  }
  return X_OK; 
}

