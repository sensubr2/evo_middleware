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
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  PPVOfferEventListImpl.java           						*
 *  Author              :  Amit Goel                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation class of PPVOfferEventList         	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   sujaln  $$Date:   May 03 2007 16:01:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_MULTI_OFFER_START]//
package com.nds.core.epg.si.offer;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.offer.PPVOfferEventList;

/**
 * <p>
 * <code>PPVOfferEventListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>PPVOfferEventListImpl</code> will implements the <code>EventList</code>
 * interface.
 * </p>
 */
public class PPVOfferEventListImpl extends ListIteratorImpl implements
		PPVOfferEventList {

	/**
	 * Constructor of the DVB Event list implementation.
	 * 
	 */
	public PPVOfferEventListImpl(final int offerId, final int startIndex, final int numberOfEvents) {
		int ret = JNI.ERROR;

		// get the number of events returned for this offer.
		ret = natGetNumberOfItemsInThisOffer(offerId, startIndex,
				numberOfEvents);

		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.add(new DVBEventImpl());
				} catch (Exception e) {
					/*
					 * reduadant block never will execute in this case but it
					 * requied for the java compilation.
					 */
				}
			}
			// get the native data.
			ret = natGetEventListInThisOffer(this.getListObjectArray(), 0, ret);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e) {
				/*
				 * reduadant block never will execute in this case but it
				 * requied for the java compilation.
				 */
			}
		}

	}

	private static native int natGetNumberOfItemsInThisOffer(int offerId,
			int startIndex, int numberOfEvents);

	private static native int natGetEventListInThisOffer(Object[] eventList,
			int startIndex, int numberOfEvents);

}
//[FEATURE_MULTI_OFFER_END]//

