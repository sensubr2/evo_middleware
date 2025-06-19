/*****************************************************************************
*  Copyright (c) 2000 - 2004 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : iEngine
*  Task/Module Name : iVideoGuard header
*  File Name        : ivg.h
*  Author           : Will Gibson
*  Creation Date    : 07/09/2004
*
*  Description      : iVideoGuard functionality
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   gibsonw  $$Date:   May 13 2005 11:18:20  $
*
******************************************************************************/
#ifndef IVG_H
#define IVG_H
#define IVG_CO_UPDATE_NOTIFY_REQUESTED_MASK     (0x01)
#define IVG_HASH_FILE_UPDATE_NOTIFY_REQUESTED_MASK     (0x01)

#ifdef FEATURE_IVG
extern STATUS IvgObjectAcquired(PL_OFS_OBJECT_ACQUIRED *pl);
extern STATUS IvgObjectNotAcquired(PL_OFS_OBJECT_NOT_ACQUIRED *pl);
extern STATUS IvgObjectUpdated(PL_OFS_MONITORED_OBJECT_UPDATED *pl);
extern void IEngineEvent_InitIvg(void *payload);
extern void IEngineEvent_CloseIvg(void);
#endif

extern void IEngineEvent_InitAppVerify(void *payload);

#endif
