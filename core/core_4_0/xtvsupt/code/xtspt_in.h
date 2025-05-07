/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  
*  File Name           :  xtspt_in.h
*  Author              :  Chris Power
*  Originated          :  
*
*  Description         :  XTV Support module internal header file
*                      :
******************************************************************************/

#ifndef __XTSPT_IN_H__
#define __XTSPT_IN_H__


typedef enum eit_pf_running_status
{
  UNDEFINED,
  NOT_RUNNING,
  STARTS_IN_FEW_SECONDS,
  PAUSING,
  RUNNING
}EIT_PF_RUNNING_STATUS;

/* xc_supt.c */
/* X-Connection Information retriaval functions
   to be put into X-Connection Manager */
STATUS GetDvbEventRefOfXconnection(XCONNECTION xconnection, DVB_EVENT_REF *dvb_event_ref);

#endif /* __XTSPT_IN_H__ */
