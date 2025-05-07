/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : dal_init.h
*  Description     : prototypes for dal_init functions
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef DAL_INIT_H_INCLUDED
#define DAL_INIT_H_INCLUDED

extern int32_t cdi_start( int32_t *pwidth, int32_t *pheight,uint8_t bFillSurface);

extern int32_t cdi_start_restricted(int surface0_id, int surface1_id, int surface2_id, int surface3_id);

extern int32_t cdi_stop( void );

extern int32_t CDIGraphicsDevices_Init(void);

extern int32_t cdi_refreshLock(uint16_t timeout);

extern int32_t cdi_refreshUnLock(void);

extern int32_t cdi_viewportLock(uint16_t timeout);

extern int32_t cdi_viewportUnLock( void);

extern void CDIGraphicsDevices_DeInit(void);
#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
extern int32_t CDIGetskipxEGLStreamDeviceTerminateStatus(void);
extern void CDISetskipxEGLStreamDeviceTerminateStatus(int32_t skipTerminateStatus);
#endif /* GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED */
#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
extern int32_t CDIGraphicsInitOnPowerSaveModeOff(void);
#endif /* GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT */
int32_t CDIReopenGraphicsContigMemoryDevice(void);
void CDIGraphicsCloseContigMemoryDevice(void);

#endif
