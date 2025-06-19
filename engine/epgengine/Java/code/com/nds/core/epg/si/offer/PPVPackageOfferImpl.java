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
 *  File Name           :  PPVPackageOfferImpl.java                   						*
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

import com.nds.epg.si.offer.PPVOffer;
import com.nds.epg.si.offer.PPVOfferList;
import com.nds.epg.si.offer.PPVPackageOffer;


public class PPVPackageOfferImpl extends PPVOfferImpl implements PPVPackageOffer
{

	private PPVOfferList programOffersInPackage = null;	

	public PPVPackageOfferImpl(final PPVOffer offer)
	{
		super(offer);
	}

	public PPVOfferList getProgramOffersInPackage()
	{
		final int numOfOffers = this.getNumOfItemsInThisOffer();
		final int offerId = this.getOfferId();

		programOffersInPackage = new PPVOfferListImpl(offerId, numOfOffers);
		
		return programOffersInPackage;
	}	
	
}
//[FEATURE_MULTI_OFFER_END]//

