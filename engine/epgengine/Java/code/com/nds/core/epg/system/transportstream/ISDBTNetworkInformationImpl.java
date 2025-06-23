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
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.core.epg.system.transportstream              *
 *  File Name           :  ISDBTNetworkInformationImpl.java                     *
 *  Author              :  Guruprasad Jois                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Class to deal with ISDB terrestrial network module   *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *                                                                              *
 *                                                                              *
 *                                                                              *
 *                                                                              *
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.transportstream.ISDBTNetworkInformation;

/**
 * Class <CODE>ISDBTNetworkInformationImpl</CODE> provides capability to
 * define terrestrial frequency spectrum using which the list of TransportStream
 * will be created dynamically for the network scanning.
 * <p>
 * For example, User can specify a start frequency (Say 0x01114000), end
 * frequency (Say 0x01114020), the step frequency (Say 0x10) and other
 * terrestrial delivery input as fixed data. Then the list of TransportStream
 * will be {0x01114000,0x217020,0x10,3,1},
 * {0x01114010,0x217020,0x10,3,0},
 * {0x01114020,0x217020,0x10,3,0}
 */
public class ISDBTNetworkInformationImpl extends NetworkInformationImpl
		implements ISDBTNetworkInformation {

	private int[] transmissionMode;

	private int[] guardInterval;

	private long startFreq;

	private long endFreq;

	private long stepFreq;

	public ISDBTNetworkInformationImpl() {
		super(NETWORK_INFO_TYPE_ISDB_TERRESTRIAL);

		this.transmissionMode = new int[] {0};
		this.guardInterval = new int[] {0};
		this.startFreq = 0;
		this.endFreq = 0;
		this.stepFreq = 0;
	}

	/**
	 * Method to set the start frequency range
	 *
	 * @param startFrequency
	 *            Frequency from where the scanning has to be started
	 *
	 * @throws IllegalArgumentException -
	 *             This exception will be raised if the input frequency is <= 0
	 */
	public void setStartFrequency(long startFrequency)
			throws IllegalArgumentException {
		if (startFrequency <= 0)
			throw new IllegalArgumentException("Invalid start frequency");
		this.startFreq = startFrequency;
	}

	/**
	 * Method to get the start frequency range
	 *
	 * @return start frequency
	 */
	public long getStartFrequency() {
		return this.startFreq;
	}

	/**
	 * Method to set the end frequency range
	 *
	 * @param endFrequency
	 *            Frequency till where the scanning has to be done
	 *
	 * @throws IllegalArgumentException -
	 *             This exception will be raised if the input frequency is <= 0
	 */
	public void setEndFrequency(long endFrequency)
			throws IllegalArgumentException {
		if (endFrequency <= 0)
			throw new IllegalArgumentException("Invalid end frequency");
		this.endFreq = endFrequency;
	}

	/**
	 * Method to get the end frequency range
	 *
	 * @return end frequency
	 */
	public long getEndFrequency() {
		return this.endFreq;
	}

	/**
	 * Method to set the step frequency. This will be used to increment the
	 * start frequency.
	 *
	 * @param stepFrequency
	 *            Frequency which is used as the step value to contruct dynamic
	 *            TS list
	 *
	 * @throws IllegalArgumentException -
	 *             This exception will be raised if the input frequency is < 0
	 */
	public void setStepFrequency(long stepFrequency)
			throws IllegalArgumentException {
		if (stepFrequency < 0)
			throw new IllegalArgumentException("Invalid step frequency");
		this.stepFreq = stepFrequency;

	}

	/**
	 * Method to get the step frequency. This will be used to increment the
	 * start frequency.
	 *
	 * @return step frequency
	 */
	public long getStepFrequency() {
		return this.stepFreq;
	}

	/**
	 * Method to set the guard interval
	 *
	 * @param guardInterval
	 *            Guard Interval value of the transmission (mutiple values for
	 *            the spectrum can be specified)
	 *
	 * @throws IllegalArgumentException
	 *             This exception will be raised if the input guard interval is <
	 *             0
	 */
	public void setGuardInterval(int[] guardInterval)
			throws IllegalArgumentException {
		if ((guardInterval == null) || (guardInterval.length <= 0))
			throw new IllegalArgumentException("Invalid guard interval value");
		this.guardInterval = new int[guardInterval.length];
		System.arraycopy(guardInterval, 0, this.guardInterval, 0,
				guardInterval.length);
	}

	/**
	 * Method to get the guard Interval
	 *
	 * @return guard interval
	 */
	public int[] getGuardInterval() {
		return this.guardInterval;
	}

	/**
	 * Method to set the transmission mode
	 *
	 * @param mode
	 *            Transmission Mode indicates the number of carriers in an OFDM
	 *            frame (mutiple values for the spectrum can be specified)
	 *
	 * @throws IllegalArgumentException
	 *             This exception will be raised if the input transmission mode
	 *             is < 0
	 */
	public void setTransmissionMode(int[] mode)
			throws IllegalArgumentException {
		if ((mode == null) || (mode.length <= 0))
			throw new IllegalArgumentException("Invalid transmission mode value");
		this.transmissionMode = new int[mode.length];
		System.arraycopy(mode, 0, this.transmissionMode, 0, mode.length);
	}

	/**
	 * Method to get the transmission mode
	 *
	 * @return transmission mode
	 */
	public int[] getTransmissionMode() {
		return this.transmissionMode;
	}
}

