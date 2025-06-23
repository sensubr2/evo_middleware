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
 *  File Name           :  ATSCTerrestrialDeliveryDescriptorImpl.java        	*
 *  Author              :  Praveen K                                           	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with terrestrial network module    *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.transportstream.ATSCTerrestrialDeliveryDescriptor;
import com.nds.epg.system.transportstream.ATSCTerrestrialModulationTypes;

/**
 * <code>ATSCTerrestrialDeliveryDescriptorImpl</code> provides an interface to
 * the application to get the tuning parameters for a ATSC terrestrial tuner
 * 
 */
public class ATSCTerrestrialDeliveryDescriptorImpl implements
		ATSCTerrestrialDeliveryDescriptor {

	private long frequency;

	private int modulation;

	public ATSCTerrestrialDeliveryDescriptorImpl() {
		frequency = 0;
		modulation = 0;
	}

	/**
	 * Method to set the frequency.
	 * 
	 * @param frequency
	 *            frequency of the delivery descriptor.
	 */
	public void setFrequency(final long frequency) {
		if (frequency <= 0) {
			throw new IllegalArgumentException("Invalid Frequency");
		}
		this.frequency = frequency;
	}

	/**
	 * Gets the frequency.
	 * 
	 * @return frequency of the ATSCTerrestrialDeliveryDescriptor
	 */
	public long getFrequency() {
		return this.frequency;
	}

	/**
	 * Stes the modulation
	 * 
	 * @param modulation
	 *            modulation type of the descriptor.
	 */
	public void setModulation(final int modulation) {
	    if ((modulation < ATSCTerrestrialModulationTypes.SCTE_MODE_1) && 
	        (modulation > ATSCTerrestrialModulationTypes.VSB_16LEVEL)) {
            throw new IllegalArgumentException("Invalid Modulation");
        }
		this.modulation = modulation;
	}

	/**
	 * Gets the Modulation scheme used
	 * 
	 * @return modulation scheme as defined in
	 *         com.nds.epg.system.transportstream.#ModulationType
	 * @see com.nds.epg.system.transportstream.#ModulationType for modulation
	 *      scheme values
	 */
	public int getModulation() {
		return this.modulation;
	}
}
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//
