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
* Parameters    :   None
* Returns       :   None
*
*****************************************************************************/
void HDMI_CEC_Init(void);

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

#endif /* FEATURE_HDMI_CEC_SUPPORT */

#endif /* _HDMICEC_H_ */
