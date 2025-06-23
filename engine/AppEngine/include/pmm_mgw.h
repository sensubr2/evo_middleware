/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  AppEngine
*  Task/Module Name     :  All PMM specific implementation for MGW
*  File Name            :  pmm_mgw.h
*  Author               :  Abhay Kant
*  Originated           :
*
*  Description          :  AppEngine interface to check the HDD spin down status and notify to core accordingly.
*                               Only after the notification send from here; DLD will initiate the file download
*
******************************************************************************/


/*******************************************************************************
      *  Function Name : PMMMGW_EventHandler
      *  Description   : Handles the events specific to MGW IPC SW download. Currently
      *                  1. Check HDD spin down state and mark it in use and if it's spin down
                            then wait for the HDD spin up and then notify core to intiate IP SW download
                          2. Mark the client power usage as off
      *
      *  Parameters    : [in] event
      *                  [in] payload - http response data
      *  Changes       :
      *  Returns       : OK if success else ERROR
******************************************************************************/
STATUS PMMMGW_EventHandler(ULONG event, void *payload);

void   PMMMGW_Init(void);


