/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi    								*
 *  File Name           :  HistoryInfo.java                						*
 *  Author              :  SHIV KEDIA                                      	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with PPV History Info from NVRAM  	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.core.content.Content;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.DVBString;

/**
 * <p>
 * <code>HistoryInfo</code> provides an interface for the PPV History Info from
 * NVRAM for all PPV Evnets.
 * </p>
 * 
 * <p>
 * It provides methods for the application to get the History Info from NVARM
 * for all PPV Event.
 * </p>
 * 
 * <p>
 * <code>History Info</code> shall have the Content Information which Application might be interested in.
 * Hence, it inherits <code>Content</code>.
 * </p>
 */
public interface HistoryInfo  extends Content{

	/**
	 * Content type for History Info from NVRAM
	 */
	public static final int CONTENT_TYPE_VOD = 0x01;

	public static final int CONTENT_TYPE_PDL = 0x02;

	public static final int CONTENT_TYPE_PPV = 0x04;

	/**
	 * Below content type added for group/bundle assets.
	 */
	public static final int CONTENT_TYPE_GROUP = 0x08;

	/**
	 * Below content type added for Buy to own assets.
	 */
	public static final int CONTENT_TYPE_BUY_TO_OWN = 0x10;

	/**
	 * Below content type added for Buy to own groups.
	 */
	public static final int CONTENT_TYPE_GROUP_BUY_TO_OWN = 0x20;
	
	/**
	 * Below content type added for ISU groups.
	 */
	public static final int CONTENT_TYPE_GROUP_ISU = 0x40;

	/**
	 * @deprecated Use the new method
	 *  { @link# getEventName(false) }
	 *
	 * Method returns the Event Name of the event in the TV(DVB) Language which
	 * was configured currently for SI database.
	 *
	 * @return String of the Event Name in TV Language from NVRAM.
	 */
	public String getEventName();

	/**
	 * Method returns the Event Name of the event in the TV(DVB) Language which
	 * was configured currently for SI database depending on the parsingRequired value passed.
	 *.This API can be used to retrieve the event name for XPUSH events.Depending on parsing value
	 * the event name will be returned as only event name or event name and collection name together.
	 *
	 * @return String of the Parsed Event Name
	 */
	public String getEventName(boolean parsingRequired);

	/*
	 * @deprecated Use the new method
	 *   { @link# getEventNameWithDVBEncoding(false) }
	 *
	 * Method to get the event name in DVB string format.
	 *
	 * @return DVBString of the Event Name in TV Language from NVRAM.
	 */
	public DVBString getEventNameWithDVBEncoding();

	/**
	 * Method to get the event name in DVB string format based on the parsingRequired value passed.
	 * This API can be used to retrieve the event name in DVB string format for XPUSH events.Depending on parsing value
	 * the event name will be returned as only event name or event name and collection name together.
	 *.
	 * @return DVBString of the Parsed Event Name
	 */
	public DVBString getEventNameWithDVBEncoding(boolean parsingRequired);

	/**
	 * Method to get a string representing the price of the purchased event.
	 *
	 * @return The price string of the purchased event from NVRAM.
	 */
	public String getPriceString();

	/**
	 * Method to get a int representing the content type of the History Infofor
	 * PPV event. <br>
	 * <B>NOTE:</B> When History Information is retrieved through GSA approach,
	 * then this API will not be valid as the server currently is not providing
	 * this info .</br>
	 * 
	 * @return The content Type
	 *         CONTENT_TYPE_VOD/CONTENT_TYPE_PDL/CONTENT_TYPE_PPV
	 *         /CONTENT_TYPE_GROUP/CONTENT_TYPE_BUY_TO_OWN
	 *         /CONTENT_TYPE_GROUP_BUY_TO_OWN int of the purchased
	 *         event from NVRAM. <br>
	 *         <B>NOTE:</B> This method will return valid value only in SC
	 *         purchase where this info is stored in NVRAM.
	 */
	public int getContentType();

	/**
	 * Get the expiration date of the purchase
	 *
	 * @return A long value representing the date of expiration of the purchase.
	 */
	public long getExpirationDate();

	/**
	 * Get the purchase date of the purchase
	 *
	 * @return A long value representing the date of purchase of the purchase.
	 */
	public long getPurchaseDate();

	/**
	 * Determine whether this purchased event has been viewed or not.[From CARD]<br>
	 * <B>NOTE:</B> When History Information is retrieved through GSA approach,
	 * then this API will not be valid as the server currently is not providing
	 * this info .</br>
	 * 
	 * @return TRUE if viewed, FALSE otherwise.
	 */
	public boolean isViewed();

	/**
	 * 1.Get the XTVEventLocator for PDL / PPV / XTV Event (Only if programID
	 * present in nvram is still valid) otherwise it will throw
	 * InvalidLocatorException
	 * 
	 * 2.Get the XTVEventLocator for Zapper(Inside the XTVEventLocator programID
	 * will be valid NVRAM slot number)
	 * 
	 * 3.Get the IPEventLocator for VOD (Here we can get the progremID and
	 * catalog ID from NVARM through IPLocator. Here program ID is valid
	 * AssetProgramID)
	 * 
	 * 4. Get the Locator for CONTENT_TYPE_GROUP(Here the ProgramID and Catalog
	 * ID will be inavlid for Group)
	 * 
	 * <br>
	 * <B>NOTE:</B> When History Information is retrieved through GSA approach,
	 * then this API will not be valid as the server currently is not providing
	 * this info .</br>
	 * 
	 * @return Locator Object of the dvb event.
	 * 
	 * @throws InvalidLocatorException
	 *             IF LOCATOR is not LOCATOR_TYPE_XTV_EVENT
	 */
	public Locator getEventLocator() throws InvalidLocatorException;

	/**
	 * Below method will return the EPG buffer allocated in PPV History
	 * structure of NVRAM.
	 *
	 * @return byte array contains epg info in the NVRAM PPV structure.
	 */
	public byte[] getExPurchaseData();

	/**
	 * Below method can be used to write the extended purchase data field of
	 * NVRAM for a particular history information object.
	 *
	 * @param data
	 *            purchase extended information that needs to be over ridden in the
	 *            NVRAM .
	 * @throws InvalidParameterException
	 *             if passed byte array is not proper.
	 * @throws BookingException
	 *             if NVRAM set operation goes failed for this particular
	 *             history info object.
	 */
	public void setExPurchaseData(byte[] data)
			throws InvalidParameterException, BookingException;
}
