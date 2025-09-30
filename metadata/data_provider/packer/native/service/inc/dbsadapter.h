/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Service
*  File Name            : dbsadapter.h
*  Author               : Devendhiran Subbaiah
*  Originated           : 05-Feb-2014
*
*  Description          : This module is resposible for configuring the 
*                         data provider module and processing the SI table 
*                         event notification from dp task
*
******************************************************************************/

#ifndef _DBSADAPTER_H_
#define _DBSADAPTER_H_

STATUS DBSAdapter_Init(void);

STATUS DBSAdapter_SetStorageConfigParams(void);

DBC_CLIENT_HANDLE DBSAdapter_GetClientHandle(void);

#endif /* _DBSADAPTER_H_ */

