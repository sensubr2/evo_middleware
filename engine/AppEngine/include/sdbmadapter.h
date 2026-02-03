/************************************************************************************
*
*   Copyright (c) 2006       : NDS - News Digital Systems
*
*   P R O P R I E T A R Y       C O N F I D E N T I A L
*
*   The copyright of this document is vested in News Digital Systems Ltd.without
*   whose prior written permission its contents must not be published,adapted
*   or reproduced in any form or disclosed or issued to any third party.
*
**************************************************************************************
*
*   Project Name        :  AppEngine
*   Task/Module Name    :  sdbmadapter
*   File Name           :  sdbmadapter.h
*   Author              :  Ravichandranr
*   Originated          :
*   Description         :  This module is used to deal with servcie database module
*
*************************************************************************************
*   Modification History
*   ---------------------
*   $Revision:               $$Author:                       $$Date:                 $

*************************************************************************************/
#ifndef _SDBMADAPTER_H_
#define _SDBMADAPTER_H_

#include "sdbm_ex.h"

/**********************************************************************************************
*
* Function Name		:	SDBMAdapter_init(void)
*
* Description 		:   This function is used to initialise sdbm module with client value
                        and register the callback function with sdbm module
*
*
* Arguments			:	void
*
* Returns			:   STATUS  OK-if success ,otherwise not
*
***********************************************************************************************/
STATUS SDBMAdapter_init(void);

/**********************************************************************************************
*
* Function Name		:   SDBMAdapter_InitGlobals(void)
*
* Description       :   This function is used to initialise sdbm module with client values
                        that has to be called before nvram reset function call.
*
*
* Arguments         :   void
*
* Returns           :   STATUS  OK-if success ,otherwise not
*
***********************************************************************************************/
STATUS SDBMAdapter_InitGlobals (void);

SDBM_CLIENT_HANDLE SDBMAdapter_GetHandle(void);

STATUS SDBMAdapter_SetStorageConfigParams(void);

#endif /* SDBMADAPTER */

