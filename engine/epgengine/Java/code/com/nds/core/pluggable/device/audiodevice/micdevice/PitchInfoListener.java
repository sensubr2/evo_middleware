/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Karaoke
*  Task/Module Name    :  com.nds.core.pluggable.device.audiodevice.micdevice
*  File Name           : PitchInfoListener
*  Author              : briju mohan
*  Originated          :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
package com.nds.core.pluggable.device.audiodevice.micdevice;

/**
 * Listener interface for handling pitch information notifications
 */
public interface PitchInfoListener {

	/**
	 * This Method will be invoked when the Pitch information for a mic device is
	 * recieved.
	 *
	 * @param pitchInfo
	 *           {@link com.nds.core.pluggable.device.audiodevice.micdevice.PitchInfoEvent} object
	 *           for the corresponding
	 * {@link com.nds.core.pluggable.device.audiodevice.micdevice.MicDevice} object
	 *
	 */
	public void pitchInfoChanged(PitchInfoEvent pitchInfo);
}