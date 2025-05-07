/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Power Management
*  Task/Module Name    :  Power Manager interface
*  File Name           :  power_mgr.h
*  Author              :  Sushma
*  Originated          :  26 June 2012
*
*  Description         :  Prototypes and definitions for
*                         changes to Power manager interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.00  $$Author:   Sushma  $$Date:   Jul 25 2007 10:56:56  $
*
******************************************************************************/

#ifndef _POWER_MGR_H_
#define _POWER_MGR_H_

#ifdef POWER_MGR_SUPPORT
void PowerManager_Init(void);
#endif
STATUS GetSTBOpMode(OPERATING_MODES *mode);
STATUS SetSTBOpMode (OPERATING_MODES mode, ULONG alarm_duration);
#ifdef PASSIVE_STANDBY_SUPPORT
void DeterminePowerDeviceConfig (void);
#endif
BOOLEAN IsAnalogOutputCapsSet(void);

#ifdef ENABLE_LP64_SUPPORT
STATUS CheckSTBOperationModeTimeout(OPERATING_MODES mode, ULONG timer);
void SettingSTBOpMode(OPERATING_MODES mode, ULONG timer);
#endif /* ENABLE_LP64_SUPPORT */

#endif /* #ifndef _POWER_MGR_H_ */

