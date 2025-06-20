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
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  PurchaseOptionFilter.java	   						*
 *  Author              :  Latish Gianchandani                                 	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:36:04  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.videoguard;

import com.nds.core.epg.videoguard.PurchaseOptionFilterImpl;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * This filter is used to request a PurchaseOptionList of the specified type. A
 * broadcaster can offer various type of purchases for the same event according
 * to different scenarios for example: <br>
 * Purchasing the current program only</br> <br>
 * Purchasing a series of episodes</br> <br>
 * Choice of viewing or recording a program, or both</br> The PurchaseOptionList
 * can list options for event viewing, event recording or both. Further the user
 * can specify whether it wants to get the system recommended best purchase
 * option to be given, or if desired the user can use its own logic to determine
 * the best purchase option.
 */

public abstract class PurchaseOptionFilter {
	/**
	 * This mask can be used to request a purchase option for viewing an event.
	 * It can be combined (ORed) with the other mask RECORDING_OPTION_MASK to
	 * get the purchase options for both viewing and recording an event.
	 */
	public static final int VIEWING_OPTION_MASK = 0x01;

	/**
	 * This mask can be used to request a purchase option for the recording a
	 * event. It can be combined (ORed) with the other mask VIEWING_OPTION_MASK
	 * to get the purchase options for both viewing & recording an event.
	 */
	public static final int RECORDING_OPTION_MASK = 0x02;

	/**
	 * This mask can be used to request all the purchase options for a event. It
	 * is different from filter VIEWING_OPTION_MASK | RECORDING_OPTION_MASK when
	 * setBestOptionOnly(true) is used, as it will return only one best option
	 * and not one each for viewing and recording.
	 */
	public static final int ALL_OPTION_MASK = 0xFF;

	/**
	 * Get an instance of the PurchaseOptionFilter object. Note: The application
	 * should set the required filter values, to create a valid Purchase option
	 * filter.
	 * 
	 * @return PurchaseOptionFilter object
	 */
	static public PurchaseOptionFilter getPurchaseOptionFilter() {
		return new PurchaseOptionFilterImpl();
	}

	/**
	 * Set the Purchase Option type that is desired i.e., for viewing or
	 * recording.
	 * 
	 * @param purchaseOptionTypeMask
	 *            VIEWING_OPTION_MASK or RECORDING_OPTION_MASK or combination
	 *            thereof
	 * @throws InvalidParameterException
	 *             if the purchase option mask is invalid.
	 */
	public abstract void setPurchaseOptionType(int purchaseOptionTypeMask)
			throws InvalidParameterException;

	/**
	 * This method gets information on the purchase option filter type. The
	 * filter indicates what type of purchase option is requested, for viewing
	 * or record purchase options.
	 * 
	 * @return purchseOptionMask VIEWING_OPTION_MASK or RECORDING_OPTION_MASK or
	 *         combination thereof
	 */
	public abstract int getPurchaseOptionType();

	/**
	 * Set the parameter of the filter that decides whether Only the best option
	 * is to be fetched.
	 * 
	 * @param bestOption
	 *            true if Only the best option is desired. false if all the
	 *            options are required.
	 */
	public abstract void setBestOptionOnly(boolean bestOption);

	/**
	 * Get the parameter of the filter that decides whether Only the best option
	 * is to be fetched.
	 * 
	 * @return bestOption true if Only the best option will be fetched, false if
	 *         all the options are being fetched.
	 */
	public abstract boolean getBestOptionOnly();

}
