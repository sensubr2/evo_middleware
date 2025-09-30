/*****************************************************************************
*  Copyright (c) 2019  : Synamedia
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Skymexico
*  Task/Module Name    :    casm
*  File Name                  :    vgc_osd.h
*  Author                      :    Suman
*  Originated                 :
*
*  Description                :    This file contains vgc osd info feature 
*                                  :related functions
*
******************************************************************************/

#ifndef VGC_OSDINFO_H
#define VGC_OSDINFO_H

/*******************************************************************************
 *
 *  Function Name : VGCOsdInfoInit
 *  Description   : Initialize OsdInfo object using VGC APIs
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void VGCOsdInfoInit(void);

/*******************************************************************************
 *
 *  Function Name : VGCOsdInfo_HandleMessage
 *  Description   : Handling Osd Info message received from Verifier
 *
 *  Parameters    : void *payload
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void VGCOsdInfo_HandleMessage(void *payload);


#endif
