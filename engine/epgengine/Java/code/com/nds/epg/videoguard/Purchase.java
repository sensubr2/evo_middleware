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
 *  File Name           :  Purchase.java	   									*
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
 *  $Revision:   1.4  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:36:04  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventLocator;

/**
 * The object of this type is created ( from VideoGuardManager ) at the time
 * purchasing a PPV event. This object can be used to get information about the
 * purchase.
 * 
 * @see com.nds.epg.videoguard.VideoGuardManager#purchase(int purchaseMode,
 *      PurchaseOption option)
 */
public interface Purchase {

	public static final int INVALID_SLOT_NUMBER = 0xFFFFFFFF;

	/**
	 * Get the CA slot number where the purchase has been stored.
	 * 
	 * @return The card slot number of the purchase.
	 */
	public int getSlotNumber();

	/**
	 * Get the NVRAM slot number where the purchase has been stored.
	 * 
	 * @return The nvram slot number of the purchase. This nvram slot number
	 *         needs to be used when the EPG has to do PPV information
	 *         updates(last played position, asset_duration..etc...)in the
	 *         extended byte buffer of this object.
	 */
	public int getNvramSlotNumber();

	/**
	 * Method to get a string representing the price of the purchased event.
	 * 
	 * @return The price string of the purchased event.
	 */
	public String getPriceString();

	/**
	 * Get the CA Service ID for this event. This is an ID used to determine
	 * multi-part status etc. Multiple events may share an ID if they are part
	 * of the same purchase
	 * 
	 * @return The CA Service ID for this purchase.
	 */
	public int getCAServiceID();

	/**
	 * Get the expiration date of the purchase
	 * 
	 * @return A long value representing the date of expiration of the purchase.
	 */
	public long getExpirationDate();

	/**
	 * Get the purchase date of the purchase
	 * 
	 * @return A long value representing the date of purchase.
	 */
	public long getPurchaseDate();

	/**
	 * Determine whether this purchased event has been viewed or not.
	 * 
	 * @return TRUE if viewed, FALSE otherwise.
	 */
	public boolean isViewed();

	/**
	 * Determine whether the purchase has been reported via callback.
	 * 
	 * @return TRUE is reported, FALSE otherwise.
	 */
	public boolean isReported();

	/**
	 * Determine whether the purchase has been canceled or not.
	 * 
	 * @return TRUE if canceled, FALSE otherwise.
	 */
	public boolean isCancelled();

	/**
	 * @deprecated please make use of {@link #getLocator()} Returns the XTVEvent
	 *             Locator if the event is already booked, else returns the
	 *             DVBEvent Locator.
	 * 
	 * @return EventLocator.
	 */
	public EventLocator getEventLocator();
	
	/**
	 * Returns the XTVEvent Locator if the event is already booked, else returns
	 * the Locator, which is purchased.
	 * 
	 * @return Locator.
	 */
	public Locator getLocator();
	
	/**
	 * Method to get the PPV Type of purchased event.
	 * 
	 * @return PPV Type.
	 * @see com.nds.epg.videoguard.PPVType
	 */
	public int getPPVType();

	/**
	 * Below method will will provide an buffer to application to persist the
	 * application specific extra purchase details to the NVRAM slot marked for
	 * recording the purchase.
	 * 
	 * 
	 * @param data
	 *            : contains extended PPV information.
	 * @throws InvalidParameterException
	 *             if the data is null.
	 */
	public void setExPurchaseData(byte[] data) throws InvalidParameterException;
	

	/**
	 * Get the final expiration date of the purchase
	 * 
	 * @return A long value representing the date of final expiration date of the purchase.
	 */
	public long getFinalExpirationDate();
}
