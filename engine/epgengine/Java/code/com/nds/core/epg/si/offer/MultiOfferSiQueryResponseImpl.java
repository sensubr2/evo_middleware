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
 *  Task/Module Name    :  com.nds.core.epg.si								*
 *  File Name           :  SIQueryResponse.java                   						*
 *  Author              :  Amit Goel                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Generic SI Query Response object    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   May 03 2007 16:50:14  $
 *                                                                             	*
 ****************************************************************************** */
 //[FEATURE_MULTI_OFFER_START]//
package com.nds.core.epg.si.offer;

import com.nds.core.epg.appbase.DVBStringImpl;
import com.nds.core.epg.si.SIQueryResponseImpl;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.offer.MultiOfferSiQueryResponse;

/**
 * <p>
 * <code>SIQueryResponse</code> is the interface for managing the SI Query
 * request.
 * </p>
 * 
 * <p>
 * <code>SIQueryResponse</code> will provide the functionality like to cancel
 * the ongoing request, get the <code>EventList/OfferExtendedInfo</code> etc.
 * <p>
 */
public class MultiOfferSiQueryResponseImpl extends SIQueryResponseImpl
		implements MultiOfferSiQueryResponse {

	/**
	 * Default constructor
	 */
	public MultiOfferSiQueryResponseImpl(final int queryHandle) {
		super(queryHandle);
	}

	public String getOfferDescription() throws DataNotAvailableException {

		final String response = natGetMultiOfferSiQueryResponse(super.queryHandle);
		if (response == null) {
			throw new DataNotAvailableException(0, "Data Not Available");
		}
		return response;
	}

	public DVBString getOfferDescriptionDVBString()
			throws DataNotAvailableException {
		final Integer charSet = new Integer(0);
		byte[] response;

		response = natGetMultiOfferSiQueryResponseCharset(super.queryHandle,
				charSet);

		if ((response != null) || (response.length > 0)) {
			return new DVBStringImpl(response, charSet.intValue());
		} else {
			throw new DataNotAvailableException(0, "Data Not Available");
		}

	}

	private native static String natGetMultiOfferSiQueryResponse(int resTag);

	private native static byte[] natGetMultiOfferSiQueryResponseCharset(
			int resTag, Integer charSet);

}
//[FEATURE_MULTI_OFFER_END]//

