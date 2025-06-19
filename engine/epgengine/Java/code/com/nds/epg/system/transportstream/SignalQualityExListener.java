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
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.system.TransportStream
 *  File Name           :  SignalQualityExListener.java
 *  Author              :  Tushar P
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   tusharp  $$Date:   Aug 30 2006 17:53:52  $
 *
 ******************************************************************************/
package com.nds.epg.system.transportstream;

/**
 * <p>
 * SignalQualityExListener interface provides call back for signal quality extended event
 * registrations
 * </p>
 *
 */

public interface SignalQualityExListener {
	/**
	 * Called when the signal quality extended event occurs. Gives the values of
	 * the bit error rat, the signal strength, the signal quality and the carrier noise ratio.
	 *
	 * @param bitErrorRate
	 *            The number of errors in 10,000,000 bits.
	 *
	 * @param signalStrength
	 *            Indication of the current frontend input signal strength (0
	 *            indicates no signal strength and 255 indicates maximum signal
	 *            strength).
	 *
	 * @param signalQuality
	 *            This represents the margin above the minimum signal to noise
	 *            ratio (SNR) defined by DVB for a QPSK satellite STB to provide
	 *            quassi error free (QEF) reception. Value ranges from 0 to 63.
	 *
	 * @param carrierNoiseRatio
	 *            Signal to Noise Ratio on the RF.
	 *
	 */
	public void signalQualityEx(int tunerID, int bitErrorRate,
			int signalStrength, int signalQuality, int carrierNoiseRatio, int transportStreamId);
}

