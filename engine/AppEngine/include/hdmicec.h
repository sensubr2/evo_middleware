/******************************************************************************
 *  Copyright (c) 2026 Synamedia. All rights reserved.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia. Without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  HDMI CEC Module
 *  File Name           :  hdmicec.h
 *  Author              :
 *  Originated          :
 *
 ******************************************************************************/

#ifndef _HDMICEC_H_
#define _HDMICEC_H_

#ifdef FEATURE_HDMI_CEC_SUPPORT
/* System includes */
#include "type.h"

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "api_ffs.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

/*****************************************************************************
*
* Function Name :   HDMI_CEC_Init
* Description   :   Initialises the HDMI CEC module. Reads CEC configuration
*                   from NVRAM and stores it for use by the ENGAPI functions.
*                   The hdmi_cec_on_bootup_enable field is read from client config.
*                   Reads the periodic reboot reason to detect a passive-standby
*                   wakeup and skips CEC SHIM suppression in that case and for
*                   STANDBY_MODE startup so that
*                   the user's NVRAM preferences are restored when NVRAM
*                   settings are available. Resets the
*                   reboot reason to PERIODIC_REBOOT_REASON_REGULAR only when it
*                   is currently PERIODIC_REBOOT_REASON_PASSIVE_STANDBY.
* Parameters    :   None
* Returns       :   None
*
*****************************************************************************/
void HDMI_CEC_Init(void);

/*****************************************************************************
*
* Function Name :   HDMI_CEC_UpdatePeriodicRebootReasonInNvram
* Description   :   Updates the periodic reboot reason in the NVRAM record.
*                   Reads the current value and writes back only when the
*                   stored reason differs from the requested reason.
*                   Called by PMM with PERIODIC_REBOOT_REASON_PASSIVE_STANDBY
*                   before entering shutdown passive-standby mode.
* Parameters    :   reboot_reason - the periodic reboot reason to persist
* Returns       :   OK on success, ERROR on NVRAM read/write failure.
*
*****************************************************************************/
STATUS HDMI_CEC_UpdatePeriodicRebootReasonInNvram(
    PERIODIC_REBOOT_REASON reboot_reason);

/*****************************************************************************
*
* Function Name :   ENGAPIHdmiCecIsEnabled
* Description   :   Returns the current CEC master enable state from NVRAM.
* Parameters    :   cec_enable - _out_ pointer to BOOLEAN receiving the state
* Returns       :   OK on success, ERROR on failure.
*
*****************************************************************************/
STATUS ENGAPIHdmiCecIsEnabled(_out_ BOOLEAN *cec_enable);

/*****************************************************************************
*
* Function Name :   ENGAPIHdmiCecEnable
* Description   :   Sets the CEC master enable state in NVRAM and updates
*                   the module-level cached configuration on success.
* Parameters    :   cec_enable - _in_ BOOLEAN new enable state
* Returns       :   OK on success, ERROR on failure.
*
*****************************************************************************/
STATUS ENGAPIHdmiCecEnable(_in_ BOOLEAN cec_enable);

/*****************************************************************************
*
* Function Name :   ENGAPIHdmiCecIsOneTouchPlayEnabled
* Description   :   Returns the current One-Touch Play enable state from NVRAM.
* Parameters    :   one_touch_play_enable - _out_ pointer to BOOLEAN
* Returns       :   OK on success, ERROR on failure.
*
*****************************************************************************/
STATUS ENGAPIHdmiCecIsOneTouchPlayEnabled(
    _out_ BOOLEAN *one_touch_play_enable);

/*****************************************************************************
*
* Function Name :   ENGAPIHdmiCecOneTouchPlayEnable
* Description   :   Sets the One-Touch Play enable state in NVRAM and updates
*                   the module-level cached configuration on success.
* Parameters    :   one_touch_play_enable - _in_ BOOLEAN new enable state
* Returns       :   OK on success, ERROR on failure.
*
*****************************************************************************/
STATUS ENGAPIHdmiCecOneTouchPlayEnable(
    _in_ BOOLEAN one_touch_play_enable);

/*****************************************************************************
*
* Function Name :   ENGAPIHdmiCecApplyNvramSettings
* Description   :   Restores cached NVRAM CEC preferences to SHIM.
* Parameters    :   None
* Returns       :   OK / ERROR
*
*****************************************************************************/
STATUS ENGAPIHdmiCecApplyNvramSettings(void);

#endif /* FEATURE_HDMI_CEC_SUPPORT */

#endif /* _HDMICEC_H_ */
