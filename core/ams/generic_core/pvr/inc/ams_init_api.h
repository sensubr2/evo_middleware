/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Core AMS interface.
*  File Name           :  ams_init_api.h
*  Author              :  Yossi Schwarzfuchs
*  Originated          :  01-08-2011
*
*  Description         :  AMS ...
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef AMS_AMSINITAPI_H
#define AMS_AMSINITAPI_H

#include "xtvser_common.h"

#ifdef AMS_REGISTER_FOR_XTV_ACTIVITY
#define AMS_CLIENT_NAME         "AMS"

#endif

extern AMS_STATUS AMS_EnterMode(XSYSTEM_MODE_BITMASK mode,
						 XSYSTEM_MODE_ACTION 	action,
						 XINIT_CHANGE_MODE_CALLBACK cb_func,
						 XULONG	compTag);

extern AMS_STATUS AMS_Init();

#ifdef AMS_REGISTER_FOR_XTV_ACTIVITY
/*call back function to register in XTV to get notification for safety HDD remove*/
extern XSTATUS AMS_StopXTVDeviceActivity (XDEVMAN_PHYSICAL_DEVICE_HANDLE hPhyDevice,
                                          XINIT_STOP_DEVICE_REASON reason,
                                          XULONG userData);
#endif

#endif /*AMS_AMSAPI_H*/

