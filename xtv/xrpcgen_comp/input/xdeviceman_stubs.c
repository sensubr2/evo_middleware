/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV
*  Task/Module Name    :
*  File Name           :
*  Author              : Julia Uvarov
*  Originated          :
*
*  Description         : Stubs for XDEVICEMAN
*						  
******************************************************************************/

/* system include files */


#include "x37_gen.h"

#include <stdio.h>
#include <string.h>



XSTATUS XDEVICEMAN_RegisterClient(XCHAR * clientName , XULONG notifyDevices,
           DEVICEMAN_CLIENT_HANDLE * phClient  )
           	{ 
           	return XSTATUS_OK;
           	}

XSTATUS XDEVICEMAN_UnregisterClient(DEVICEMAN_CLIENT_HANDLE hClient)
	 	{ 
           	return XSTATUS_OK;
           	}

 XSTATUS XDEVICEMAN_SetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
              DEVICEMAN_DEVICE device,
               XBOOL isPowerNeeded)
                	{ 
           	return XSTATUS_OK;
           	}

XSTATUS XDEVICEMAN_GetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
               DEVICEMAN_DEVICE device,
               XBOOL * pIsPowerNeeded        )
                	{ 
           	return XSTATUS_OK;
}
 

 XSTATUS XDEVICEMAN_GetPowerState(DEVICEMAN_DEVICE device,
          DEVICEMAN_POWER_STATE * pPowerState          )
           	{ 
           	return XSTATUS_OK;
           	}


	



