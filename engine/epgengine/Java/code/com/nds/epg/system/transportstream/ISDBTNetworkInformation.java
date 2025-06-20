/* *******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems               *
 *                                                                               *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L                *
 *********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.         *
 * without whose prior written permission its contents must not be published,    *
 * adapted or reproduced in any form or disclosed or issued to any third party.  *
 *********************************************************************************
 *                                                                               *
 *  Project Name        :  VMEngine                                              *
 *  Task/Module Name    :  com.nds.core.epg.system.transportstream               *
 *  File Name           :  ISDBTNetworkInformation.java                          *
 *  Author              :  Guruprasad Jois                                       *
 *  Originated          :                                                        *
 *                                                                               *
 *  Description         :  Interface to deal with ISDB terrestrial network module*
 *                      :                                                        *
 *                                                                               *
 *********************************************************************************
 *                                                                               *
 *                                                                               *
 *                                                                               *
 *                                                                               *
 *                                                                               *
 ******************************************************************************  */


package com.nds.epg.system.transportstream;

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

public interface ISDBTNetworkInformation extends NetworkInformation {

	/**
	 * Method to set the start frequency range
	 *
	 * @param startFrequency
	 *            Frequency from where the scanning has to be started
	 *
	 * @throws IllegalArgumentException
	 *             - This exception will be raised if the input frequency is <= 0
	 */
	public void setStartFrequency(long startFrequency)
			throws IllegalArgumentException;

	/**
	 * Method to get the start frequency range
	 *
	 * @return start frequency
	 */
	public long getStartFrequency();

	/**
	 * Method to set the end frequency range
	 *
	 * @param endFrequency
	 *            Frequency till where the scanning has to be done
	 *
	 * @throws IllegalArgumentException
	 *             - This exception will be raised if the input frequency is <= 0
	 */
	public void setEndFrequency(long endFrequency)
			throws IllegalArgumentException;

	/**
	 * Method to get the end frequency range
	 *
	 * @return end frequency
	 */
	public long getEndFrequency();

	/**
	 * Method to set the step frequency. This will be used to increment the
	 * start frequency.
	 *
	 * @param stepFrequency
	 *            Frequency which is used as the step value to contruct dynamic
	 *            TS list
	 *
	 * @throws IllegalArgumentException
	 *             - This exception will be raised if the input frequency is < 0
	 */
	public void setStepFrequency(long stepFrequency)
			throws IllegalArgumentException;

	/**
	 * Method to get the step frequency. This will be used to increment the
	 * start frequency.
	 *
	 * @return step frequency
	 */
	public long getStepFrequency();

	/**
	 * Method to set the guard interval
	 *
	 * @param guardInterval
	 *            Guard Interval value of the transmission (mutiple values for
	 *            the spectrum can be specified). Possible values of the
	 *            Guard interval can be
	 *            GuardInterval.GUARD_INTERVAL_1_4
	 *            GuardInterval.GUARD_INTERVAL_1_8
	 *            GuardInterval.GUARD_INTERVAL_1_16
	 *            GuardInterval. GUARD_INTERVAL_1_32
	 *
	 * @throws IllegalArgumentException
	 *             This exception will be raised if the input guard interval is
	 *             < 0
	 */
	public void setGuardInterval(int[] guardInterval)
			throws IllegalArgumentException;

	/**
	 * Method to get the guard Interval
	 *
	 * @return guard interval
	 */
	public int[] getGuardInterval();

	/**
	 * Method to set the transmission mode
	 *
	 * @param mode
	 *            Transmission Mode indicates the number of carriers in an OFDM
	 *            frame (multiple values for the spectrum can be specified)
	 *            Possible values of Transmission mode can be
	 *            TransmissionMode.TRANSMISSION_MODE_2K
	 *            TransmissionMode.TRANSMISSION_MODE_8K
	 *            TransmissionMode.TRANSMISSION_MODE_4K
	 *
	 * @throws IllegalArgumentException
	 *             This exception will be raised if the input transmission mode
	 *             is < 0
	 */
	public void setTransmissionMode(int[] mode)
			throws IllegalArgumentException;

	/**
	 * Method to get the transmission mode
	 *
	 * @return transmission mode
	 */
	public int[] getTransmissionMode();

}
