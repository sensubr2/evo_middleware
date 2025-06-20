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
*  File Name           : MicDevice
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

import com.nds.core.pluggable.device.audiodevice.AudioDevice;


/**
 * <p>
 * <code>MicDevice</code> Interface used to control the Mic device.
 * </p>
 */
public interface MicDevice extends AudioDevice{


	/**
	 * Method to set the Mic sensitivity in dB
	 *
	 * @param sensitivity
	 * 		sensitivity value in the range [-120 to 0dB]
	 *
	 * @throws IllegalArgumentException
	 *      if sensitivity is not in the valid range
	 *
	 * @return if the sensitivity was set successfully or not.
	 */
	public boolean setMicSensitivity(int sensitivity) throws IllegalArgumentException;


	/**
	 * Method to install a listener for recieving the pitch information.
	 *
	 * @param listener
	 *		the {@link com.nds.core.pluggable.device.audiodevice.micdevice.PitchInfoListener}
	 *      to be installed for recieving pitch information.
	 *
	 */
	public void addPitchInformationListener(PitchInfoListener listener);

	/**
	 * Method to remove the listener installed for recieving the pitch information.
	 *
	 * @param listener
	 *		the {@link com.nds.core.pluggable.device.audiodevice.micdevice.PitchInfoListener}
	 *      to be removed.
	 *
	 */
	public void removePitchInformationListener(PitchInfoListener listener);
}



