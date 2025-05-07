/*****************************************************************************
*  Copyright (c) 2018 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            : Core
*  Task/Module Name        : MWService
*  File Name               : rf4ce_dbus_thread.h
*  Author                  : 
*  Originated              : 
*  Description             : Header for dbus thread init
*
******************************************************************************/

#ifndef __RF4CE_DBUS_THREAD__
#define __RF4CE_DBUS_THREAD__

extern "C" {


#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

/*******************************************************************************
 *  Function Name : DBUS_RF4CE_Adaptor_init
 ******************************************************************************/
 /*!
 *  \brief        This function creates thread and register with DBC by providing listerner call back function
 *
 *  \param[in]    None.
 *
 *  \return       None.
 *

 ******************************************************************************/
 void DBUS_RF4CE_Adaptor_init(void);	

}


#endif /* !__RF4CE_DBUS_THREAD__ */
