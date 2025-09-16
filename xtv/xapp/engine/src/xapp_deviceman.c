/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

   

  
  ===========================================================================
   File name: xapp_deviceman.c    Author: juvarov  Date: 16/06/08

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xapp.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
unsigned int DeviceManClient;

#if !defined (XTVSER_CONFIG_PROJECT_MOR)
#define DEVICEMAN_DEVICE  E_DEVICEMAN_DEVICE_ALL
#else
#define DEVICEMAN_DEVICE  E_DEVICEMAN_DEVICE_DISK1
#endif

/*****************************************************************************\
  \Private Functions Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */


/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/

/* deviceman */

/*===========================================================================*/
XSTATUS XAPP_DEVICEMAN_SetClientPowerNeed( _in_ XBOOL IsPowerNeeded) 
/*!<
  \Description: 
  \Parameters:
      \- isPowerNeeded
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status= XSTATUS_OK; 

	XBOOL is_main;

    XAPP_SCRIPTGEN_XAPP_DEVICEMAN_SetClientPowerNeed(&is_main, IsPowerNeeded);

    status = XDEVICEMAN_SetClientPowerNeed (DeviceManClient,
											   DEVICEMAN_DEVICE,
											   IsPowerNeeded);

	if (IsPowerNeeded){
		XAPP_Debug ( status, "XDEVICEMAN_GetClientPowerNeed: set pIsPowerNeeded as [XTRUE] , returned status [%d]", status) ;
	}else{
		XAPP_Debug ( status, "XDEVICEMAN_GetClientPowerNeed: set pIsPowerNeeded as [XFALSE] , returned status [%d]", status) ;
	}

	XAPP_UpdatePrintFlag(is_main);
	return status ;
}


/*===========================================================================*/
XSTATUS XAPP_DEVICEMAN_GetClientPowerNeed(_out_ XBOOL* IsPowerNeeded) 
/*!<
  \Description: 
  \Parameters:
      \- isPowerNeeded
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
XSTATUS status = XSTATUS_OK; 

status = XDEVICEMAN_GetClientPowerNeed(DeviceManClient,DEVICEMAN_DEVICE, IsPowerNeeded);
XAPP_Debug ( status, "XDEVICEMAN_GetClientPowerNeed: pIsPowerNeeded [%d] , returned status [%d]", *IsPowerNeeded , status) ;

return status ;
}

/*===========================================================================*/
XSTATUS XAPP_DEVICEMAN_Init()
/*!<
  \Description: 
  \Parameters:
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*==========================================================================*/
{
	   XSTATUS status = XSTATUS_OK;	
	   XCLIENT_ID client_id;
	    char client_name[20];  
	   DeviceManClient = DEVICEMAN_CLIENT_HANDLE_INVALID;

#if ! defined (XTVSER_CONFIG_XTV_4_2)

	   status = XAPP_GetClient (&client_id);  

           sprintf_s(client_name,sizeof (client_name), "%s%d",XAPP_CLIENT_NAME,0);
//*JU@NDS XTV 1.0.6 and above have this function with 4 parameters instead of 3*/
#if ! defined (XAPP_PROJECT_XTV6_5)
		         
		status = XDEVICEMAN_RegisterClient (client_name,
											    client_id,
												DEVICEMAN_DEVICE,
											&DeviceManClient);     
		XAPP_Debug ( status, "XDEVICEMAN_RegisterClient: deviceman_client_id [%d] for client_id [%d], client_name [%s] , returned status [%d]", DeviceManClient, client_id, client_name, status ) ;	     
#else
	   	status = XDEVICEMAN_RegisterClient (XAPP_CLIENT_NAME,
												DEVICEMAN_DEVICE,
											&DeviceManClient);     
#endif

	/*	status = XDEVICEMAN_SetClientPowerSave (DeviceManClient,
											   DEVICEMAN_DEVICE,
											   XTRUE);*/ 
    
		status = XDEVICEMAN_SetClientPowerNeed (DeviceManClient,
											   DEVICEMAN_DEVICE,
											   XTRUE);
#endif
		return status;
}
