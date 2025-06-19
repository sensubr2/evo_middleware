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
 *  File Name           :  PPVOfferFilterImpl.java                   						*
 *  Author              :  Amit Goel                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation PPV Offer Filter to specify the conditions for offer list       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   May 03 2007 16:50:14  $
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.si.offer;

import  com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.offer.PPVOfferFilter;
import com.nds.epg.appbase.InvalidParameterException;

public class PPVOfferFilterImpl extends PPVOfferFilter
{

	private EventLocator evtLoc;

	private int offerFilterType;

	private int offerId;

    private int pageNumber;

    private int genreId;
    

	public PPVOfferFilterImpl(final int type)
	{
		offerFilterType = type;
	}

	public int getPPVOfferFilterType()
	{
		return offerFilterType;
	}

	public void setEventLocator(final EventLocator evtLoc) throws InvalidParameterException
	{
		if(evtLoc != null){
			offerFilterType = OFFER_FILTER_EVENT;
			this.evtLoc = evtLoc;
		}
		else
		{
			throw new InvalidParameterException(0,"invalid or null event locator");
		}
	}

	public void setOfferId(final int offerId)
	{
		this.offerId = offerId;
	}

	public EventLocator getEventLocator()
	{
		return evtLoc;
	}

	public int getOfferId()
	{
		return offerId;
	}

    public void setGenreId(final int genreId)
    {
        this.genreId = genreId;
    }
    
    public int getGenreId()
    {
        return genreId;
    }

    public void setPageNumber(final int pageNumber)
    {
        this.pageNumber = pageNumber;
    }

    public int getPageNumber()
    {
        return pageNumber;
    }
}
