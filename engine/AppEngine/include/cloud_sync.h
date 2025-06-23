/******************************************************************************
*           Copyright (c) 2016       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco.                          *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface fot syncing UPM in headend with    *
						 NVRAM												  *
*  File Name           :  cloud_sync.h                                        *
*  Author              : Anil Chatty                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Engine interface fot syncing UPM in headend with    *
*                         NVRAM.                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/*******************************************************************************
 *  Function Name : CloudSync_Init
 *  Description   : Initialises the module specific resources
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void CloudSync_Init(void);

/*******************************************************************************
 *  Function Name : CloudSync_EventHandler
 *  Description   :
 *
 *  Parameters    : [in] event
 *                  [in] payload - http response data
 *  Changes       :
 *  Returns       : OK if success else ERROR
 ******************************************************************************/
STATUS CloudSync_EventHandler(ULONG event, void *payload);

/*******************************************************************************
 *  Function Name : CloudSync_Perform_ForcedSync
 *  Description   : utility to trigger blocked channels forced sync
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK if success else ERROR
 ******************************************************************************/
STATUS CloudSync_Perform_ForcedSync(void);


/*******************************************************************************
 *  Function Name : CloudSync_Perform_Sync
 *  Description   : utility to trigger update of the value to cloud
 *                   currently only deployment mode supported
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK if success else ERROR
 ******************************************************************************/
STATUS CloudSync_Perform_Sync(ULONG event);

