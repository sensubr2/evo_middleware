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
 *  File Name           :  ATSCTerrestrialNetworkInformation.java        		*
 *  Author              :  Praveen K                                           	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with terrestrial network module    *
 ****************************************************************************** */
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
package com.nds.epg.system.transportstream;

/**
 * Interface <CODE>ATSCTerrestrialNetworkInformation</CODE> provides capability
 * to define terrestrial frequency spectrum using which the list of Delivery
 * will be created dynamically for the network scanning.
 * <p>
 * For example, User can specify a start frequency (Say 0x01114000), end
 * frequency (Say 0x01114010), the step frequency (Say 0x10) and modulation as
 * VSB_8LEVEL
 */
public interface ATSCTerrestrialNetworkInformation extends NetworkInformation {
	/**
	 * Method to set the start frequency range
	 * 
	 * @param startFrequency
	 *            Frequency from where the scanning has to be started
	 * 
	 * @throws IllegalArgumentException
	 *             - This exception will be raised if the input frequency is <=
	 *             0
	 */
	public abstract void setStartFrequency(long startFrequency);

	/**
	 * Method to get the start frequency range
	 * 
	 * @return start frequency
	 */
	public abstract long getStartFrequency();

	/**
	 * Method to set the end frequency range
	 * 
	 * @param endFrequency
	 *            Frequency till where the scanning has to be done
	 * 
	 * @throws IllegalArgumentException
	 *             - This exception will be raised if the input frequency is
	 *             less than start frequency
	 */
	public abstract void setEndFrequency(long endFrequency);

	/**
	 * Method to get the end frequency range
	 * 
	 * @return end frequency
	 */
	public abstract long getEndFrequency();

	/**
	 * Method to set the step frequency. This will be used to increment the
	 * start frequency to create the delivery list.
	 * 
	 * @param stepFrequency
	 *            Frequency which is used as the step value to construct dynamic
	 *            Delivery list
	 * 
	 * @throws IllegalArgumentException
	 *             - This exception will be raised if the input frequency is < 0
	 */
	public abstract void setStepFrequency(long stepFrequency);

	/**
	 * Method to get the step frequency. This will be used to increment the
	 * start frequency.
	 * 
	 * @return step frequency
	 */
	public abstract long getStepFrequency();

	/**
	 * Method to set the modulation.
	 * 
	 * @param modulation
	 *            This will be used to filter signal of specified modulation
	 *            type.
	 * 
	 * @throws IllegalArgumentException
	 *             - If the modulation is not of any supported type for ATSC. If
	 *             the given modulation type is <
	 *             {@link com.nds.epg.system.transportstream.ModulationType.ATSC_TRANSMISSION_SCTE_MODE_1}
	 *             or >
	 *             {@link com.nds.epg.system.transportstream.ModulationType.ATSC_TRANSMISSION_ATSC_16VSB}
	 */
	public abstract void setModulation(int modulation);

	/**
	 * Method to get the modulation. This will be used to filter signal of
	 * specified modulation type
	 * 
	 * @return modulation
	 */
	public abstract int getModulation();
}
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//
