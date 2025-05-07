/*****************************************************************************
*  Copyright (c) 2001  : NDS/CISCO
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  dld_fg
*  File Name           :  ndldmgw.h
*  Author              :  souravdu
*  Originated          :  16/04/18
*
*  Description         :  This file provides interface to initiate IPC Software Image download
*
******************************************************************************/

#ifndef NDLDMGW_INCLUDED
#define NDLDMGW_INCLUDED

void DLDMGW_ParseIpcDldEmm(DOWNLOAD_EMM *emm);
void DLDMGW_TableAcquried(TABLE_TYPE table, void *payload);
void DLDMGW_HandleNullConsumerUpdate(void *payload);
void DLDMGW_AcAcquired(void *payload);
void DLDMGW_ModuleAcquired(void *payload);
void DLDMGW_ModuleAcquisitionFailed(void *payload);
void DLDMGW_ModuleAcquisitionOnHddReady(void);
void DLDMGW_StartDownload(void);
void DLDMGW_Init(void);
void DLDMGW_DisableIpcDldOnHddFormat(void);
#endif /* NDLDMGW_INCLUDED */

