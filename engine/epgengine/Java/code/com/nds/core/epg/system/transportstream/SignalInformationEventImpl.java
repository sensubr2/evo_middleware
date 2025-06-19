/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.system.transportstream              * 
 *  File Name           :  SignalInformationEventImpl.java                      *
 *  Author              :  Ravichandranr                                        *
 *  Originated          :                                                       *                                                                             
 *  Description         :  This class implements the Signal Information Event   *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:       $$Author:        $$Date:       $                           *
 *                                                                              *
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.transportstream.SignalInformationEvent; 
/**
 * This Data Class is used to notify signal quality information to Application.
 * when signal quality is monitored. It gives the values of the bit error rate,
 * signal strength, signal quality and carrier noise ratio.
 */
public class SignalInformationEventImpl implements SignalInformationEvent {

	/* Mask value to retrieve the tuner id from the signal source */
	private static final int TUNER_ID_MASK = 0x0000000F;

	/* bitErrorRate- The number of errors in 10,000,000 bits. */
	private int bitErrorRate;

	/**
	 * SignalStrength-Indication of the current front-end input signal strength
	 * (0 indicates no signal strength and 255 indicates maximum signal
	 * strength)
	 */
	private int signalStrength;

	/**
	 * SignalQuality- This represents the margin above the minimum signal to
	 * noise ratio (SNR) defined by DVB for a QPSK satellite STB to provide
	 * quassi error free (QEF) reception. Value ranges from 0 to 63
	 */
	private int signalQuality;

	/**
	 * CarrierNoiseRatio- Signal to Noise Ratio on the RF.
	 */
	private int carrierNoiseRatio;

	/*
	 * SignalSource - Indicates the monitored signal source
	 */
	private int signalSource;

	
	/* Method to initialize the object with signal source */
	public SignalInformationEventImpl(final int signalSource) {
		this.signalSource = signalSource;
		this.bitErrorRate = 0;
		this.signalStrength = 0;
		this.signalQuality = 0;
		this.carrierNoiseRatio = 0;
	}

	/* Method to initialize the object */
	public SignalInformationEventImpl(final int signalSource,
			final int bitErrorRate, final int signalStrength,
			final int signalQuality, final int carrierNoiseRatio) {
		this.signalSource = signalSource;
		this.bitErrorRate = bitErrorRate;
		this.signalStrength = signalStrength;
		this.signalQuality = signalQuality;
		this.carrierNoiseRatio = carrierNoiseRatio;
	}

	/**
	 * This Method is used to get the BitErrorRate from SignalQualityStatus
	 */
	public int getBitErrorRate() {
		return bitErrorRate;
	}

	/**
	 * This Method is used to get the TunerID from SignalQualityStatus
	 */
	public int getTunerID() {
		return (signalSource & TUNER_ID_MASK);
	}

	/**
	 * This Method is used to get the Signal Strength from SignalQualityStatus
	 */
	public int getsignalStrength() {
		return signalStrength;
	}

	/**
	 * This Method is used to get the Signal Quality from SignalQualityStatus
	 */
	public int getSignalQuality() {
		return signalQuality;
	}

	/**
	 * This Method is used to get the Carrier Noise Ratio from
	 * SignalQualityStatus
	 */
	public int getCarrierNoiseRatio() {
		return carrierNoiseRatio;
	}

	/**
	 * This method returns the signal source from SignalInformationStatus with
	 * which monitoring was triggered.
	 */
	public int getSignalSource() {
		return signalSource;
	}
}
