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
 *  File Name           :  PPVOfferListImpl.java                   						*
 *  Author              :  Amit Goel                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  PPV Offer List Impl maintaining collection of PPVOffer objects       	*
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

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.offer.PPVOffer;
import com.nds.epg.si.offer.PPVOfferFilter;
import com.nds.epg.si.offer.PPVOfferList;

public class PPVOfferListImpl extends ListIteratorImpl implements PPVOfferList {

	private PPVOfferFilterImpl offerFilter = null;

	public PPVOfferListImpl(final int offerId, int numOfOffers) {
		for (int i = 0; i < numOfOffers; i++) {
			try {
				this.add(new PPVOfferImpl());
			} catch (UnsupportedOperationException e) {
				/*
				 * reduadant block never will execute in this case but it
				 * requied for the java compilation.
				 */
			} catch (IllegalStateException e) {
			}
		}
		// fill the object array.
		if (numOfOffers > 0) {
			numOfOffers = natGetProgramOffersInPackage(
					this.getListObjectArray(), 0, numOfOffers);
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

	public PPVOfferListImpl(final PPVOfferFilter filter) {

		int numOfItems = 0;

		offerFilter = new PPVOfferFilterImpl(filter.getPPVOfferFilterType());

		switch (offerFilter.getPPVOfferFilterType()) {
		case PPVOfferFilter.OFFER_FILTER_EVENT:
			try {
				offerFilter.setEventLocator(filter.getEventLocator());
			} catch (InvalidParameterException e) {

			}
			break;
		case PPVOfferFilter.OFFER_FILTER_PACKAGE:
			offerFilter.setOfferId(filter.getOfferId());
			break;
		case PPVOfferFilter.OFFER_FILTER_PROGRAM:
			offerFilter.setPageNumber(filter.getPageNumber());
			offerFilter.setGenreId(filter.getGenreId());
			break;
		default:
			break;
		}

		numOfItems = natGetNumberOfOffers(offerFilter);
		if (numOfItems > 0) {
			// create the object array.
			for (int i = 0; i < numOfItems; i++) {
				try {
					this.add(new PPVOfferImpl());
				} catch (Exception e) {
					/*
					 * reduadant block never will execute in this case but it
					 * requied for the java compilation.
					 */
				}
			}
			// fill the object array.
			natGetOfferList(offerFilter, this.getListObjectArray(), 0,
					numOfItems);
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

	public Object previous() throws NoSuchElementException {
		PPVOffer offer = (PPVOffer) (super.previous());
		offer = getOffer(offer);
		return offer;
	}

	public Object next() throws NoSuchElementException {
		PPVOffer offer = (PPVOffer) (super.next());
		offer = getOffer(offer);
		return offer;
	}

	public Object elementAt(final int index) throws NoSuchElementException {
		PPVOffer offer = (PPVOffer) (super.elementAt(index));
		offer = getOffer(offer);
		return offer;
	}

	public Object getCurrentElement() throws NoSuchElementException {
		PPVOffer offer = (PPVOffer) (super.getCurrentElement());
		offer = getOffer(offer);
		return offer;
	}

	private PPVOffer getOffer(final PPVOffer offer) throws NoSuchElementException {
		PPVOffer actualOffer = null;
		switch (offer.getOfferType()) {
		case PPVOffer.PACKAGE_OFFER:
			actualOffer = new PPVPackageOfferImpl(offer);
			break;
		case PPVOffer.PROGRAM_OFFER:
			actualOffer = new PPVProgramOfferImpl(offer);
			break;
		default:
			break;
		}
		if (actualOffer == null) {
			throw new NoSuchElementException("Unsupported Offer Type");
		}
		return actualOffer;
	}

	// implementation of native Offer list methods.
	private static native int natGetNumberOfOffers(PPVOfferFilterImpl filter);

	private static native int natGetOfferList(PPVOfferFilterImpl filter,
			Object obj[], int startIndex, int numItems);

	private static native int natGetProgramOffersInPackage(Object obj[],
			int startIndex, int numItems);

}
//[FEATURE_MULTI_OFFER_END]//

