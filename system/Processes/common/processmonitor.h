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
*  Project Name        :  Process information
*  Task/Module Name    :
*  File Name           :  processmonitor.h
*  Author              :
*  Originated          :
*
*  Description         : Populate the configured process information from
*                        process .cfg file
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Jan 29 2012 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/

/*****************************************************************************
 Defines
 ****************************************************************************/

typedef STATUS (*PROCMONITOR_SendMsgToSelf)(void);

/*****************************************************************************
 Structure & Enums
 ****************************************************************************/

/*****************************************************************************
 Function prototype
 ****************************************************************************/
 /* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
uintptr_t APIProcessMonitorThreadRegister( UBYTE *threadname, pthread_t tid, PROCMONITOR_SendMsgToSelf callback );
STATUS APIProcessMonitorIAmAlive(void * handle);
#else
uint32_t APIProcessMonitorThreadRegister( UBYTE *threadname, pthread_t tid, PROCMONITOR_SendMsgToSelf callback );
STATUS APIProcessMonitorIAmAlive(uint32_t handle);
#endif
