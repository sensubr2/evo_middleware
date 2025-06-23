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
 *  Task/Module Name    :  com.nds.core.epg.xtvsi							    *
 *  File Name           :  HistoryInfoImpl.java        						    *
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.HistoryInfo;
import com.nds.epg.appbase.DVBString;
import com.nds.core.epg.appbase.DVBStringImpl;
import com.nds.core.content.ContentSourceType;
import com.nds.core.content.ContentOriginType;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
import com.nds.core.epg.appbase.ContentUtilImpl;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//

/**
 * <p>
 * <code>HistoryInfoImpl</code> is the implementation of
 * <code>HistoryInfo</code>interface.
 * </p>
 *
 */
public class HistoryInfoImpl implements HistoryInfo {

	/**
	 * Event Name from NVARM.
	 */

	private DVBString eventNameWithDVBEncoding;

	/**
	 * Parsed Event Name from NVARM.This means that we are parsing to remove the
	 * collection name and keep only the event name.
	 */

	private DVBString parsedEventNameWithDVBEncoding;

	/**
	 * represent EPG Information buffer inside the PPV History Info structure of
	 * NVRAM
	 */
	private byte[] exPurchaseData;

	/**
	 * Represented History Info Event Name from NVARM.
	 */
	private String eventName;

	/**
	 * represent History Info Parsed Event Name from NVARM.This means that we are
	 * parsing to remove the collection name and keep only the event name.
	 */
	private String parsedEventName;

	/**
	 * Represented History Info price string from NVARM.
	 */
	private String price = null;

	/**
	 * Represented unified identifier string from NVARM.
	 */
	private String contentIdentifier = null;

	/**
	 * Represented History Info expiration date from CARD.
	 */
	private long expirationDate;

	/**
	 * Represented History Info purchase date of purchase from CARD.
	 */
	private long purchaseDate;

	/*
	 * Event Program ID for IPEvents it's asset programID.
	 */
	private int programeID;

	/*
	 * IP Event Catalog ID.
	 */
	private int catalogID;

	/**
	 * represents the content Type [VOD/PDL/PPV].
	 */
	private int contentType;

	/**
	 * Represented History Info viewed from CARD [viewed/not viewed].
	 */
	private int viewed;

	/**
	 * NVRAM slot number that is mapped to the smart card slot
	 * number.
	 */
	private int slotNumber;

	public HistoryInfoImpl() {
		this.eventNameWithDVBEncoding = new DVBStringImpl();
		this.parsedEventNameWithDVBEncoding = new DVBStringImpl();
	}

	/**
	 * Method returns the Event Name of the event in the TV(DVB) Language which
	 * was configured currently for SI database.
	 *
	 * @return String of the Event Name in TV Language from NVRAM.
	 */
	public String getEventName() {
		return this.eventName;
	}

	/**
	 * Method returns the Event Name of the event in the TV(DVB) Language which
	 * was configured currently for SI database.parsingRequired is a parameter
	 * which decides whether to return parsedEventName or event name.
	 *
	 * @return String of the Parsed Event Name if parsingRequired is true else
	 * Event Name in TV Language from NVRAM.
	 */
	public String getEventName(final boolean parsingRequired) {
		if(parsingRequired == true)
		{
			return this.parsedEventName;
		}
		else
		{
			return this.eventName;
		}
	}

	/* Method to get the event name in DVB string format.
	 *
	 * @return DVBString of the Event Name in TV Language from NVRAM.
	 */
	public DVBString getEventNameWithDVBEncoding(){
		return this.eventNameWithDVBEncoding;
	}

	/* Method to get the event name in DVB string format.parsingRequired is a
	 * parameter which decides whether to return parsedEventNameWithDVBcoding or
	 * eventNameWithDVBEncoding.
	 *
	 * @return DVBString of the Parsed Event Name if parsingRequired is true else
	 * DVBString of the Event Name in TV Language from NVRAM.
	 */
	public DVBString getEventNameWithDVBEncoding(final boolean parsingRequired) {
		if(parsingRequired == true)
		{
			return this.parsedEventNameWithDVBEncoding;
		}
		else
		{
			return this.eventNameWithDVBEncoding;
		}
	}

	/**
	 * Method to get a string representing the price of the purchased event.
	 *
	 * @return The price string of the purchased event from NVRAM.
	 */
	public String getPriceString() {
		return this.price;
	}

	/**
	 * Method to get a int representing the content type of the History Info for
	 * PPV event.
	 *
	 * @return The content Type
	 *         CONTENT_TYPE_VOD/CONTENT_TYPE_PDL/CONTENT_TYPE_PPV/
	 *         CONTENT_TYPE_GROUP/CONTENT_TYPE_BUY_TO_OWN/
	 *         CONTENT_TYPE_GROUP_BUY_TO_OWN/CONTENT_TYPE_GROUP_ISU int of the purchased
	 *         event from NVRAM.
	 */
	public int getContentType() {
		return this.contentType;
	}

	/**
	 * Get the expiration date of the purchase [From CARD]
	 *
	 * @return A long value representing the date of expiration of the purchase.
	 */
	public long getExpirationDate() {
		return this.expirationDate;
	}

	/**
	 * Get the Purchase date of the purchase [From CARD]
	 *
	 * @return A long value representing the date of Purchase of the purchase.
	 */
	public long getPurchaseDate() {
		return this.purchaseDate;
	}

	/**
	 * Determine whether this purchased event has been viewed or not.[From CARD]
	 *
	 * @return TRUE if viewed, FALSE otherwise.
	 */
	public boolean isViewed() {
		return this.viewed != 0;
	}

	/**
	 * 1.Get the XTVEventLocator for PDL / PPV / XTV Event.[Only if programID
	 * present in nvram is still valid] otherwise it will throw
	 * InvalidLocatorException
	 *
	 * 2.Get the XTVEventLocator for Zapper.[Inside the XTVEventLocator
	 * programID will be valid NVRAM slot number]
	 *
	 * 3.Get the IPEventLocator for VOD.[Here we can get the progremID and
	 * catalog ID from NVARM through IPLocator. here program ID is valid
	 * AssetProgramID]
	 *
	 * @return Locator Object of the dvb event.
	 *
	 * @throws InvalidLocatorException
	 *             IF LOCATOR is not LOCATOR_TYPE_XTV_EVENT
	 */
	public Locator getEventLocator() throws InvalidLocatorException {
		Locator loc = null;
		switch (this.contentType) {
		case CONTENT_TYPE_VOD:
			loc = new IPEventLocatorImpl(this.catalogID, this.programeID);
			break;
		case CONTENT_TYPE_PPV:
		case CONTENT_TYPE_PDL:
		case CONTENT_TYPE_BUY_TO_OWN:
			if (natIsValidXTVProgramID(this.programeID)) {
				loc = new XTVEventLocatorImpl(this.programeID);
			} else {
				throw new InvalidLocatorException(0, "Invalid Program ID");
			}
			break;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
		case CONTENT_TYPE_GROUP:
		case CONTENT_TYPE_GROUP_BUY_TO_OWN:
		case CONTENT_TYPE_GROUP_ISU:
			loc = ContentUtilImpl.getLocator(this.contentIdentifier);
			break;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//
		default:
			throw new InvalidLocatorException(0, "Invalid");
		}
		return loc;
	}

	/**
	 * Below method will return the EPG buffer allocated in PPV History
	 * structure of NVRAM. The below return buffer is set by EPG through
	 * setEPGInfoBuffer(byte[]data) from package com.nds.epg.videoguard.Purchase
	 * the size of buffer is configurable from memcfg.h.
	 *
	 * @return byte array contains epg info in the NVRAM PPV structure.
	 */
	public byte[] getExPurchaseData() {
		return exPurchaseData;
	}

	/**
	 * Below method can be used to write the extended purchase data field of
	 * NVRAM for a particular history information object.
	 *
	 * @param data
	 *            purchase extended information that need to be over ride in the
	 *            NVARM .
	 * @throws InvalidParameterException
	 *             if passed byte array is not proper.
	 * @throws BookingException
	 *             if NVRAM set operation goes failed for this particular
	 *             history info object.
	 */
	public void setExPurchaseData(final byte[] data)
			throws InvalidParameterException, BookingException {
		if (data == null) {
			throw new InvalidParameterException(0, "Invalid Extended Purchase Data");
		}
		try {
			VideoGuardManager.updateExtendedPurchaseData(this.slotNumber, data);
		} catch (VideoGuardException e) {
			throw new BookingException(BookingException.SET_FAILED);
		}
	}

	public int getOrigin() {
		int originType;
		/*
		 * If Content Type is either VOD/PDL/PPV/GROUP, then content's origin is
		 * LOCAL
		 */
		switch (this.contentType) {
		case CONTENT_TYPE_VOD:
		case CONTENT_TYPE_PPV:
		case CONTENT_TYPE_PDL:
		case CONTENT_TYPE_GROUP:
		case CONTENT_TYPE_BUY_TO_OWN:
		case CONTENT_TYPE_GROUP_BUY_TO_OWN:
		case CONTENT_TYPE_GROUP_ISU:
			originType = ContentOriginType.LOCAL;
			break;

		default:
			/*
			 * As of now, for Purchase history contentType is not filled. Hence
			 * hardcoding the origin type.
			 */
			originType = ContentOriginType.REMOTE_NETWORK;
			break;
		}
		return originType;
	}

	public int getSource() {
		return ContentSourceType.TYPE_PURCHASE_HISTORY;
	}

	/* Native methods */
	/*Below method with check the program id present in NVRAM with xtv progID
	 validity*/
	private static native boolean natIsValidXTVProgramID(int programID);

}
