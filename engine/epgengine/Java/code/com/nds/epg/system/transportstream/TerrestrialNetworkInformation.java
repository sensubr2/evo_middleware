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
 *  Task/Module Name    :  com.nds.epg.system.transportstream					*
 *  File Name           :  TerrestrialNetworkInformation.java        			*
 *  Author              :  Saravanan KR                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with terrestrial network module    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 * 																				*
 * 																				*
 * 																				*
 * 																				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * Interface <CODE>TerrestrialNetworkInformation</CODE> provides capability to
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
public interface TerrestrialNetworkInformation extends NetworkInformation {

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
			throws InvalidParameterException;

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
	 * @throws InvalidParameterException -
	 *             This exception will be raised if the input frequency is < 0
	 */
	public void setEndFrequency(long endFrequency)
			throws InvalidParameterException;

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
	 * @throws InvalidParameterException -
	 *             This exception will be raised if the input frequency is < 0
	 */
	public void setStepFrequency(long stepFrequency)
			throws InvalidParameterException;

	/**
	 * Method to get the step frequency. This will be used to increment the
	 * start frequency.
	 * 
	 * @return step frequency
	 */
	public long getStepFrequency();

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
	public void setBandwidth(int[] bandwidth) throws InvalidParameterException;

	/**
	 * Method to get the bandwidth
	 * 
	 * @return bandwidth
	 */
	public int[] getBandwidth();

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
			throws InvalidParameterException;

	/**
	 * Method to get the hierarchy info
	 * 
	 * @return hierarchy info
	 */
	public int[] getHierarchyInfo();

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
	public void setLowCodeRate(int[] codeRate) throws InvalidParameterException;

	/**
	 * Method to get the low code rate value
	 * 
	 * @return low code rate value
	 */
	public int[] getLowCodeRate();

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
			throws InvalidParameterException;

	/**
	 * Method to get the high code rate value
	 * 
	 * @return high code rate value
	 */
	public int[] getHighCodeRate();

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
			throws InvalidParameterException;

	/**
	 * Method to get the constellation
	 * 
	 * @return constellation
	 */
	public int[] getConstellation();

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
			throws InvalidParameterException;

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
	 *            frame (mutiple values for the spectrum can be specified)
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input transmission mode
	 *             is < 0
	 */
	public void setTransmissionMode(int[] mode)
			throws InvalidParameterException;

	/**
	 * Method to get the transmission mode
	 * 
	 * @return transmission mode
	 */
	public int[] getTransmissionMode();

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
			throws InvalidParameterException;

	/**
	 * Method to get the other frequency flag
	 * 
	 * @return other frequency flag
	 */
	public int[] getOtherFrequencyFlag();

}
