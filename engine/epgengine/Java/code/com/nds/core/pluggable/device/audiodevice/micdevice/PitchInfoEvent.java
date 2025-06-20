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
 *  File Name           : PitchInfoEvent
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
 * The <code>PitchInfoEvent</code> class is used to provide the pitch
 * information for a mic device.
 */
public class PitchInfoEvent {

	/** Private fields */
	private int pitch;

	PitchInfoEvent(final int pitchval) {
		pitch = pitchval;
	}

	/**
	 * Method to get the pitch value corresponding to a
	 * {@link com.nds.core.pluggable.device.audiodevice.micdevice.MicDevice}
	 * object
	 * 
	 * @return the pitch value.
	 */
	public int getPitch() {
		return pitch;
	}

}