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
 *  File Name           :  ATSCTerrestrialDeliveryDescriptor.java        	    *
 *  Author              :  Praveen K                                           	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with terrestrial network module    *
 ********************************************************************************/
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
package com.nds.epg.system.transportstream;

/**
 * <code>ATSCTerrestrialDeliveryDescriptor</code> provides an interface to the
 * application to control the tuning parameters for a ATSC terrestrial tuner
 * 
 */
public interface ATSCTerrestrialDeliveryDescriptor extends DeliveryDescriptor {

	/**
	 * Sets the frequency.
	 * 
	 * @param frequncy
	 *            Frequency of the ATSCTerrestrialDeliveryDescriptor
	 * 
	 * @throws IllegalArgumentException
	 *             If the frequency is <= 0
	 */
	public abstract void setFrequency(long frequency);

	/**
	 * Gets the frequency.
	 * 
	 * @return frequency of the ATSCTerrestrialDeliveryDescriptor
	 */
	public abstract long getFrequency();

	/**
	 * Sets the modulation type
	 * 
	 * @param modulation
	 *            Modutlation type to be used in the descriptor
	 * 
	 * @throws IllegalArgumentException
	 *             If the modulation is not supported.
	 */
	public abstract void setModulation(int modulation);

	/**
	 * Gets the Modulation scheme used
	 * 
	 * @return modulation scheme defined in
	 *         com.nds.epg.system.transportstream.#ModulationType
	 */
	public abstract int getModulation();
}
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//
