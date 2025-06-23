/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.epg.system.TransportStream
 *  File Name           :  SignalQualityListener.java
 *  Author              :  Latish G
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   surendras  $$Date:   Aug 30 2006 17:53:52  $
 *
 ******************************************************************************/
package com.nds.epg.system.transportstream;

/**
 * <p>
 * SignalQualityListener interface provides call back for signal strength
 * registrations
 * </p>
 * 
 */

public interface SignalQualityListener {
	/**
	 * Called when the signal quality event occurs. Gives the values of bit
	 * error rate and the signal Strength and signal Quality.
	 * 
	 * @param bitErrorRate
	 *            The number of errors in 10,000,000 bits.
	 * @param signalStrength
	 *            Indication of the current frontend input signal strength (0
	 *            indicates no signal strength and 255 indicates maximum signal
	 *            strength).
	 * @param signalQuality
	 *            This represents the margin above the minimum signal to noise
	 *            ratio (SNR) defined by DVB for a QPSK satellite STB to provide
	 *            quassi error free (QEF) reception. Value ranges from 0 to 63.
	 * 
	 */
	public void signalQuality(int tunerID, int bitErrorRate,
			int signalStrength, int signalQuality);
}
