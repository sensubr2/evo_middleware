/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iEngine
*  Task/Module Name    : iEngine Task header
*  File Name           : iengtask.c
*  Author              : Will Gibson
*  Originated          : Will Gibson
*
*  Description         : (header file) The iEngine task module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   GIBSONW  $$Date:   Nov 12 2001 15:49:58  $
*
******************************************************************************/ 

/* Task number */
#define IENGINE_TASK        (0x19)

/* Client ID i.e. for dealing with OFS */
#define IENGINE_CLIENT      (2)

/* iEngine event queue */
extern OS_EVENT *IENGINE_EV_QUEUE;
extern void InitIEngineTask(void);

