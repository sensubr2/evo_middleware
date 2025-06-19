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
 *  Task/Module Name    :  com.nds.core.epg.system.persistentstore				*
 *  File Name           :  LNBMode.java        									*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with persistence module          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   pramodk  $$Date:   Jul 05 2007 21:04:48  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

/**
 * Interface provides the LNBModes.
 */
public interface LNBMode {

	/**
	 * Universal mode value set to 1
	 */
	public static final int UNIVERSAL = 1;

	/**
	 * @deprecated by {@link #SATCR_DEVICE_1}
	 * <P>
	 * SatCR mode value set to 2
	 * </p>
	 */
	public static final int SATCR = 2;

	/**
	 * This ID is for setting the SATCR device1. This ID will be used only if
	 * multi SATCR device is supported.
	 */
	public static final int SATCR_DEVICE_1 = 2;

	/**
	 * This ID is for setting the SATCR device2. This ID will be used only if
	 * multi SATCR device is supported.
	 */
	public static final int SATCR_DEVICE_2 = 3;

	/**
	 * This ID is for setting the DISEQC device. 
	 */
	public static final int DISEQC = 4;

	/**
	 * SWM(Single Wire Multiswitch) mode.
	 */
	public static final int SWM = 5;

	/**
	 * This ID indicates No input connection at the RF port <br>
	 * Note : Any changes in these constants; has to reflect at
	 * transportstream.h->LNB_DEVICE
	 */
	public static final int NO_CONNECTION = 6;

	/**
	 * This ID is for setting the SuperLNB Device.
	 */
	public static final int SUPER_LNB_DEVICE = 7;

	/**
	 * This ID is for setting the SUPER_SATCR_EN50607 Device.
	 */
	public static final int SUPER_SATCR_EN50607 = 8;

	/**
	 * This ID used to represent the UserBand subsets/group
	 * from the available SatCR UserBand list
	 */
	public static final int SATCR_CONFIG_UB_SET_1 = 1;

	/**
	 * This ID used to represent the UserBand subsets/group
	 * from the available SatCR UserBand list
	 */
	public static final int SATCR_CONFIG_UB_SET_2 = 2;

	/**
	 * This ID used to represent the UserBand subsets/group
	 * from the available SatCR UserBand list
	 */
	public static final int SATCR_CONFIG_UB_SET_3 = 3;

}
