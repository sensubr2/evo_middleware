/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SHIM
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_init.h
*  Author              :
*  Originated          :
*
*  Description         :  Shim initialisation
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:           $$Date:   Sep  2 2008 14:00:00  $
*
******************************************************************************/
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/******************/
/*  LOCAL MACROS  */
/******************/

#ifndef SHIM_INIT_H
#define SHIM_INIT_H


#define SYS_DBG           SYSTEM_DBG

#define SYS_NTRY          SHIM_LOG_INTERNAL_ENTRY
#define SYS_XIT           SHIM_LOG_INTERNAL_EXIT
#define SYS_MSG           SHIM_LOG_DEBUG_HIGH
#define SYS_ERR           SHIM_LOG_ERROR

#define SYS_OPEN          open
#define SYS_CLOSE         close
#define SYS_IOCTL         ioctl

typedef HDI_STATUS (*InitFunc_t)(void);
typedef HDI_STATUS (*SetOpModeFunc_t)(OPERATING_MODES);

HDI_STATUS SHIMInitializeXsystemMode(void);
HDI_STATUS SHIMTerminateXsystemMode(void);
HDI_STATUS HDISHIM_SwitchXsystemMode(uint32_t systemMode);


#endif /*SHIM_INIT_H*/

