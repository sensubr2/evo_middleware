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
 *  Task/Module Name    :  com.nds.epg.system.TransportStream					*
 *  File Name           :  TerrestrialDeliveryDescriptor.java          			*
 *  Author              :  Saravanan KR                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Terrestrial tuning module	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  -------------------------------------------------------                    	*
 *  																		 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <code>TerrestrialDeliveryDescriptor</code> provides an interface to the
 * application to control the tuning parameters for a terrestrial tuner
 * 
 */
public interface TerrestrialDeliveryDescriptor extends DeliveryDescriptor {

	/**
	 * Method to set the frequency
	 * 
	 * @param frequency
	 *            Frequency of the terrestrial transmission
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input frequency is < 0
	 */
	public void setFrequency(long frequency) throws InvalidParameterException;

	/**
	 * Method to get the frequency
	 * 
	 * @return frequency
	 */
	public long getFrequency();

	/**
	 * Method to set the bandwidth
	 * 
	 * @param bandwidth
	 *            Bandwidth use for terrestrial transmission
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input bandwidth is < 0
	 */
	public void setBandwidth(int bandwidth) throws InvalidParameterException;

	/**
	 * Method to get the bandwidth
	 * 
	 * @return bandwidth
	 */
	public int getBandwidth();

	/**
	 * Method to set the hierarchy info
	 * 
	 * @param hierarchyInfo
	 *            The hierarchy_information specifies whether the transmission
	 *            is hierarchical
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input hierarchy info is <
	 *             0
	 */
	public void setHierarchyInfo(int hierarchyInfo)
			throws InvalidParameterException;

	/**
	 * Method to get the hierarchy info
	 * 
	 * @return hierarchy info
	 */
	public int getHierarchyInfo();

	/**
	 * Method to set the low code rate value
	 * 
	 * @param codeRate
	 *            The code_rate specifies the inner FEC scheme. Two different
	 *            code rates may be applied to two different levels of
	 *            modulation with the aim of achieving hierarchy. Transmission
	 *            then starts with the code rate for the high level of the
	 *            modulation and ends with the one for the low level
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input code rate is < 0
	 */
	public void setLowCodeRate(int codeRate) throws InvalidParameterException;

	/**
	 * Method to get the low code rate value
	 * 
	 * @return low code rate value
	 */
	public int getLowCodeRate();

	/**
	 * Method to set the high code rate value
	 * 
	 * @param codeRate 
	 *            The code_rate specifies the inner FEC scheme. Two different
	 *            code rates may be applied to two different levels of
	 *            modulation with the aim of achieving hierarchy. Transmission
	 *            then starts with the code rate for the high level of the
	 *            modulation and ends with the one for the low level
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input code rate is < 0
	 */
	public void setHighCodeRate(int codeRate) throws InvalidParameterException;

	/**
	 * Method to get the high code rate value
	 * 
	 * @return high code rate value
	 */
	public int getHighCodeRate();

	/**
	 * Method to set the constellation
	 * 
	 * @param constellation
	 *            Specifies the constellation pattern used on a terrestrial
	 *            delivery system
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input constellation is
	 *             not in the range of ModulationType.TERRESTRIAL_QPSK to
	 *             ModulationType.TERRESTRIAL_AUTO
	 * @see com.nds.epg.system.transportstream.ModulationType for possible
	 *      values.
	 */
	public void setConstellation(int constellation)
			throws InvalidParameterException;

	/**
	 * Method to get the constellation
	 * 
	 * @return constellation
	 */
	public int getConstellation();

	/**
	 * Method to set the guard interval
	 * 
	 * @param guardInterval 
	 *            Guard Interval value of the transmission
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input guard interval is
	 *             not in the range of GuardInterval.GUARD_INTERVAL_1_32 to
	 *             GuardInterval.GUARD_INTERVAL_AUTO
	 * @see com.nds.epg.system.transportstream.GuardInterval for possible values
	 */
	public void setGuardInterval(int guardInterval)
			throws InvalidParameterException;

	/**
	 * Method to get the guard Interval
	 * 
	 * @return guard interval
	 */
	public int getGuardInterval();

	/**
	 * Method to set the transmission mode
	 * 
	 * @param mode
	 *            Transmission Mode indicates the number of carriers in an OFDM
	 *            frame
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input transmission mode
	 *             is < 0
	 */
	public void setTransmissionMode(int mode) throws InvalidParameterException;

	/**
	 * Method to get the transmission mode
	 * 
	 * @return transmission mode
	 */
	public int getTransmissionMode();

	/**
	 * Method to set the other frequency flag
	 * 
	 * @param flag
	 *            This Other Frequency flag indicates whether other frequencies
	 *            are in use
	 * 
	 * @throws InvalidParameterException
	 *             This exception will be raised if the input other frequency
	 *             flag is < 0
	 */
	public void setOtherFrequencyFlag(int flag)
			throws InvalidParameterException;

	/**
	 * Method to get the other frequency flag
	 * 
	 * @return other frequency flag
	 */
	public int getOtherFrequencyFlag();

}
