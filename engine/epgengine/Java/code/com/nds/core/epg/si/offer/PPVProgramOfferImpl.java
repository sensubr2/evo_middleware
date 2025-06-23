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
 *  File Name           :  PPVProgramOfferImpl.java                   						*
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
import com.nds.epg.si.offer.PPVProgramOffer;

public class PPVProgramOfferImpl extends PPVOfferImpl implements PPVProgramOffer
{
	public PPVProgramOfferImpl(final PPVOffer offer)
	{
		super(offer);
	}
	
}
//[FEATURE_MULTI_OFFER_END]//

