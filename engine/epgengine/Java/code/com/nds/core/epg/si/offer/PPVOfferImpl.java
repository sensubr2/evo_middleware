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
 *  Task/Module Name    :  com.nds.core.epg.si.offer								*
 *  File Name           :  PPVOfferImpl.java                   						*
 *  Author              :  Amit Goel                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  PPV Offer Impl Object       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   May 03 2007 16:50:14  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_MULTI_OFFER_START]//
package com.nds.core.epg.si.offer;

import com.nds.core.epg.appbase.DVBStringImpl;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.offer.PPVOffer;
import com.nds.epg.si.offer.PPVOfferEventList;

public class PPVOfferImpl implements PPVOffer {

	protected String offerName = "";

	protected String offerReference = "";

	protected String offerPrice = "";

	protected byte[] offerFecm;

	protected int offerId = 0;

	protected int offerType = 0;

	protected int numOfItemsInThisOffer = 0;

	protected int copyProtectionFlag = 0;

	protected int genreCode = 0;

	protected int lastBroadcastDay = 0;

	protected int lastBroadcastTime = 0;

	protected int offerNameCharSet = 0;

	public PPVOfferImpl() {
		/* Default Constructor */
	}

	public PPVOfferImpl(final PPVOffer offer) {
		offerName = offer.getOfferName();
		offerPrice = offer.getOfferPrice();
		offerFecm = offer.getFECM();
		offerReference = offer.getOfferReference();
		offerId = offer.getOfferId();
		offerType = offer.getOfferType();
		numOfItemsInThisOffer = offer.getNumOfItemsInThisOffer();
		copyProtectionFlag = offer.getCopyProtectionFlag();
		genreCode = offer.getGenreCode();
		lastBroadcastDay = offer.getLastBroadcastDay();
		lastBroadcastTime = offer.getLastBroadcastTime();
		offerNameCharSet = offer.getOfferNameDVBString().getDVBCharacterSet();
	}

	public String getOfferPrice() {
		return offerPrice;
	}

	public int getLastBroadcastDay() {
		return lastBroadcastDay;
	}

	public int getLastBroadcastTime() {
		return lastBroadcastTime;
	}

	public int getCopyProtectionFlag() {
		return copyProtectionFlag;
	}

	public int getGenreCode() {
		return genreCode;
	}

	public String getOfferName() {
		return offerName;
	}

	public DVBString getOfferNameDVBString() {
		return new DVBStringImpl(offerName, offerNameCharSet);
	}

	public byte[] getFECM() {
		return offerFecm;
	}

	public String getOfferReference() {
		return offerReference;
	}

	public int getOfferId() {
		return offerId;
	}

	public int getOfferType() {
		return offerType;
	}

	public int getNumOfItemsInThisOffer() {
		return numOfItemsInThisOffer;
	}

	public PPVOfferEventList getEventsInThisOffer(final int startIndex,
			final int numberOfEvents) throws InvalidParameterException,
			InvalidLocatorException {
		if (startIndex < 0 || numberOfEvents < 0) {
			throw new InvalidParameterException(0,
					"Invalid Parameters: wrong start Index or numberOfEvents");
		}
		return new PPVOfferEventListImpl(this.offerId, startIndex,
				numberOfEvents);
	}

}
//[FEATURE_MULTI_OFFER_END]//

