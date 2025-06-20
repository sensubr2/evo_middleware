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
 *  Author              :  Praveen KP                                       	    *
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
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.transportstream.ATSCTerrestrialNetworkInformation;
import com.nds.epg.system.transportstream.ATSCTerrestrialModulationTypes;
/**
 * Interface <CODE>ATSCTerrestrialNetworkInformation</CODE> provides capability
 * to define terrestrial frequency spectrum using which network scanning will be
 * performed.
 * <p>
 * For example, User can specify a start frequency (Say 0x01114000), end
 * frequency (Say 0x01114030), the step frequency (Say 0x10) and modulation as
 * VSB_8LEVEL
 */

public class ATSCTerrestrialNetworkInformationImpl extends
		NetworkInformationImpl implements ATSCTerrestrialNetworkInformation {

	/**
	 * Start from this frequency scan will be performed.
	 */
	private long startFreq;

	/**
	 * Till endFrequency from startFrequency 0scan will be performed.
	 */
	private long endFreq;

	/**
	 * Step value to construct the delivery descriptors list.
	 */
	private long stepFreq;

	/**
	 * Modulation type.
	 */
	private int modulation;

	public ATSCTerrestrialNetworkInformationImpl() {
		super(NETWORK_INFO_TYPE_ATSC_TERRESTRIAL);

		this.startFreq = 0;
		this.endFreq = 0;
		this.stepFreq = 0;
		this.modulation = 0;
	}

	/**
	 * Method to set the start frequency range
	 * 
	 * @param startFrequency
	 *            Frequency from where the scanning has to be started
	 * 
	 * @throws IllegalArgumentException
	 *             - This exception will be raised if the input frequency is <=
	 *             0
	 * 
	 */
	public void setStartFrequency(final long startFrequency)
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
	 * @throws IllegalArgumentException
	 *             - This exception will be raised if the input frequency is
	 *             less than startFrequency
	 * 
	 */
	public void setEndFrequency(final long endFrequency)
			throws IllegalArgumentException {
		if (endFrequency < this.startFreq)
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
	 *            Frequency which is used as the step value to contsruct dynamic
	 *            Delivery list
	 * 
	 * @throws IllegalArgumentException
	 *             - This exception will be raised if the input frequency is < 0
	 */
	public void setStepFrequency(final long stepFrequency)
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
	 * Method to set the modulation.
	 * 
	 * @param modulation
	 *            This will be used to filter signal of specified modulation
	 *            type.
	 * 
	 */
	public void setModulation(final int modulation) {
	    if ((modulation < ATSCTerrestrialModulationTypes.SCTE_MODE_1) && 
	        (modulation > ATSCTerrestrialModulationTypes.VSB_16LEVEL)) {
            throw new IllegalArgumentException("Invalid Modulation");
        }
		this.modulation = modulation;
	}

	/**
	 * Method to get the modulation. This will be used to filter signal of
	 * specified modulation type
	 * 
	 * @return step frequency
	 */
	public int getModulation() {
		return this.modulation;
	}
}
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//
