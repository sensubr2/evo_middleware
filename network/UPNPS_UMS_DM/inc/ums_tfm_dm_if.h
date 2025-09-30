/*****************************************************************************
*  Copyright (c) 2013  : CISCO Video Technologies Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Companion Device
*  Task/Module Name       : UMS Data Manager, Transform(TFM) Plugin
*  File Name              : ums_tfm_dm_if.h
*  Author                 : Suresh Gani
*  Originated             :
*
*  Description            : This file is an interface header file to tranform plugin
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifdef __cplusplus
    extern "C" {
#endif

#ifndef _UMS_TFM_DM_IF_H
#define _UMS_TFM_DM_IF_H

/* initialise and termination routine interfaces */
STATUS UMS_TFM_DM_Init(void);
STATUS UMS_TFM_DM_Term(void);
STATUS UMS_DM_SetTransformHandlers(ULONG feature,BOOLEAN enabled);
#ifdef __cplusplus
};
#endif

#endif /* !_UMS_TFM_DM_IF_H */

