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
 ********************************************************************************/
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
package com.nds.epg.system.transportstream;

/**
 * The ATSCModulationTypes interface defines the different modulation types
 * scheme used for ATSC standard.
 */

public interface ATSCTerrestrialModulationTypes {
	/**
	 * ATSC Terrestrial Modulation Type - SCTE mode 1
	 */
	public static final byte SCTE_MODE_1 = 2;

	/**
	 * ATSC Terrestrial Modulation Type - SCTE mode 2
	 */
	public static final byte SCTE_MODE_2 = 3;

	/**
	 * ATSC Terrestrial Modulation Type - 8VSB
	 */
	public static final byte VSB_8LEVEL = 4;

	/**
	 * ATSC Terrestrial Modulation Type - 16 VSB
	 */
	public static final byte VSB_16LEVEL = 5;
}
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//