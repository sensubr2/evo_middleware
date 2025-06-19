/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.system.transportstream				*
 *  File Name           :  TerrestrialNetworkInformationImpl.java        		*
 *  Author              :  Saravanan KR                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to deal with terrestrial network module        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 * 																				*
 * 																				*
 * 																				*
 * 																				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.TerrestrialNetworkInformation;

/**
 * Class <CODE>TerrestrialNetworkInformationImpl</CODE> provides capability to
 * define terrestrial frequency spectrum using which the list of TransportStream
 * will be created dynamically for the network scanning.
 * <p>
 * For example, User can specify a start frequency (Say 0x01114000), end
 * frequency (Say 0x01114010), the step frequency (Say 0x10) and other
 * terrestrial delivery input as fixed data. Then the list of TransportStream
 * will be {0x01114000,0x217020,0x430,0x01,3,0,1},
 * {0x01114010,0x217020,0x430,0x01,3,0,0},
 * {0x01114020,0x217020,0x430,0x01,3,0,0}
 */
public class TerrestrialNetworkInformationImpl extends NetworkInformationImpl
		implements TerrestrialNetworkInformation {

	private int[] transmissionMode;

	private int[] constellation;

	private int[] codeRateHigh;

	private int[] guardInterval;

	private int[] bandwidth;

	private int[] hierarchy;

	private int[] codeRateLow;

	private int[] otherFreqFlag;

	private long startFreq;

	private long endFreq;

	private long stepFreq;

	public TerrestrialNetworkInformationImpl() {
		super(NETWORK_INFO_TYPE_TERRESTRIAL);

		this.transmissionMode = new int[] {0};
		this.constellation = new int[] {0};
		this.codeRateHigh = new int[] {0};
		this.guardInterval = new int[] {0};
		this.bandwidth = new int[] {0};
		this.hierarchy = new int[] {0};
		this.codeRateLow = new int[] {0};
		this.otherFreqFlag = new int[] {0};		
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
	 * @throws InvalidParameterException -
	 *             This exception will be raised if the input frequency is < 0
	 */
	public void setStartFrequency(long startFrequency)
			throws InvalidParameterException {
		if (startFrequency <= 0)
			throw new InvalidParameterException(0, "Invalid start frequency");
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
	 * @throws InvalidParameterException -
	 *             This exception will be raised if the input frequency is < 0
	 */
	public void setEndFrequency(long endFrequency)
			throws InvalidParameterException {
		if (endFrequency <= 0)
			throw new InvalidParameterException(0, "Invalid end frequency");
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
	 * @throws InvalidParameterException -
	 *             This exception will be raised if the input frequency is < 0
	 */
	public void setStepFrequency(long stepFrequency)
			throws InvalidParameterException {
		if (stepFrequency < 0)
			throw new InvalidParameterException(0, "Invalid step frequency");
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
	 * Method to set the bandwidth
	 * 
	 * @param bandwidth
	 *            Bandwidth use for terrestrial transmission (mutiple values for
	 *            the spectrum can be specified)
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input bandwidth is < 0
	 */
	public void setBandwidth(int[] bandwidth) throws InvalidParameterException {
		if ((bandwidth == null) || (bandwidth.length <= 0))
			throw new InvalidParameterException(0, "Invalid bandwidth value");
		this.bandwidth = new int[bandwidth.length];
		System.arraycopy(bandwidth, 0, this.bandwidth, 0, bandwidth.length);
	}

	/**
	 * Method to get the bandwidth
	 * 
	 * @return bandwidth
	 */
	public int[] getBandwidth() {
		return this.bandwidth;
	}

	/**
	 * Method to set the hierarchy info
	 * 
	 * @param hierarchyInfo
	 *            The hierarchy_information specifies whether the transmission
	 *            is hierarchical (mutiple values for the spectrum can be
	 *            specified)
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input hierarchy info is <
	 *             0
	 */
	public void setHierarchyInfo(int[] hierarchyInfo)
			throws InvalidParameterException {
		if ((hierarchyInfo == null) || (hierarchyInfo.length <= 0))
			throw new InvalidParameterException(0, "Invalid hierarchy value");
		this.hierarchy = new int[hierarchyInfo.length];
		System.arraycopy(hierarchyInfo, 0, this.hierarchy, 0,
				hierarchyInfo.length);
	}

	/**
	 * Method to get the hierarchy info
	 * 
	 * @return hierarchy info
	 */
	public int[] getHierarchyInfo() {
		return this.hierarchy;
	}

	/**
	 * Method to set the low code rate value
	 * 
	 * @param codeRate
	 *            The code_rate specifies the inner FEC scheme. Two different
	 *            code rates may be applied to two different levels of
	 *            modulation with the aim of achieving hierarchy. Transmission
	 *            then starts with the code rate for the high level of the
	 *            modulation and ends with the one for the low level (mutiple
	 *            values for the spectrum can be specified)
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input code rate is < 0
	 */
	public void setLowCodeRate(int[] codeRate) throws InvalidParameterException {
		if ((codeRate == null) || (codeRate.length <= 0))
			throw new InvalidParameterException(0,
					"Invalid low code rate value");
		this.codeRateLow = new int[codeRate.length];
		System.arraycopy(codeRate, 0, this.codeRateLow, 0, codeRate.length);
	}

	/**
	 * Method to get the low code rate value
	 * 
	 * @return low code rate value
	 */
	public int[] getLowCodeRate() {
		return this.codeRateLow;
	}

	/**
	 * Method to set the high code rate value
	 * 
	 * @param codeRate
	 *            The code_rate specifies the inner FEC scheme. Two different
	 *            code rates may be applied to two different levels of
	 *            modulation with the aim of achieving hierarchy. Transmission
	 *            then starts with the code rate for the high level of the
	 *            modulation and ends with the one for the low level (mutiple
	 *            values for the spectrum can be specified)
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input code rate is < 0
	 */
	public void setHighCodeRate(int[] codeRate)
			throws InvalidParameterException {
		if ((codeRate == null) || (codeRate.length <= 0))
			throw new InvalidParameterException(0,
					"Invalid high code rate value");
		this.codeRateHigh = new int[codeRate.length];
		System.arraycopy(codeRate, 0, this.codeRateHigh, 0, codeRate.length);
	}

	/**
	 * Method to get the high code rate value
	 * 
	 * @return high code rate value
	 */
	public int[] getHighCodeRate() {
		return this.codeRateHigh;
	}

	/**
	 * Method to set the constellation
	 * 
	 * @param constellation
	 *            Specifies the constellation pattern used on a terrestrial
	 *            delivery system (mutiple values for the spectrum can be
	 *            specified)
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input constellation is <
	 *             0
	 */
	public void setConstellation(int[] constellation)
			throws InvalidParameterException {
		if ((constellation == null) || (constellation.length <= 0))
			throw new InvalidParameterException(0,
					"Invalid constellation value");
		this.constellation = new int[constellation.length];
		System.arraycopy(constellation, 0, this.constellation, 0,
				constellation.length);
	}

	/**
	 * Method to get the constellation
	 * 
	 * @return constellation
	 */
	public int[] getConstellation() {
		return this.constellation;
	}

	/**
	 * Method to set the guard interval
	 * 
	 * @param guardInterval
	 *            Guard Interval value of the transmission (mutiple values for
	 *            the spectrum can be specified)
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input guard interval is <
	 *             0
	 */
	public void setGuardInterval(int[] guardInterval)
			throws InvalidParameterException {
		if ((guardInterval == null) || (guardInterval.length <= 0))
			throw new InvalidParameterException(0,
					"Invalid guard interval value");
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
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input transmission mode
	 *             is < 0
	 */
	public void setTransmissionMode(int[] mode)
			throws InvalidParameterException {
		if ((mode == null) || (mode.length <= 0))
			throw new InvalidParameterException(0,
					"Invalid transmission mode value");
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

	/**
	 * Method to set the other frequency flag
	 * 
	 * @param flag
	 *            This Other Frequency flag indicates whether other frequencies
	 *            are in use (mutiple values for the spectrum can be specified)
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input other frequency
	 *             flag is < 0
	 */
	public void setOtherFrequencyFlag(int[] flag)
			throws InvalidParameterException {
		if ((flag == null) || (flag.length <= 0))
			throw new InvalidParameterException(0,
					"Invalid other frequency flag value");
		this.otherFreqFlag = new int[flag.length];
		System.arraycopy(flag, 0, this.otherFreqFlag, 0, flag.length);
	}

	/**
	 * Method to get the other frequency flag
	 * 
	 * @return other frequency flag
	 */
	public int[] getOtherFrequencyFlag() {
		return this.otherFreqFlag;
	}
}
