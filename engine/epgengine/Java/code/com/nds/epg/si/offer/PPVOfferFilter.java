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
 *  Task/Module Name    :  com.nds.epg.si.offer								*
 *  File Name           :  PPVOfferFilter.java                   						*
 *  Author              :  Amit Goel                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  PPV Offer Filter to specify the conditions for offer list       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   May 03 2007 16:50:14  $ 	
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si.offer;

import com.nds.core.epg.si.offer.PPVOfferFilterImpl;
import  com.nds.epg.si.event.EventLocator;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.core.FeatureNotSupportedException;

/**
* abstract class <code>PPVOfferFilter</code> to provide filter mechanism so as to 
* derive PPV Offer List based on below mentioned conditional filters
*/
public abstract class PPVOfferFilter
{

	/**
	*Property to apply no filter. This will allow all  available offers in the list
	*/
	public static final int OFFER_FILTER_NONE = 0x00;

	/**
	*Property to filter the offer list based on one particular event. 
	*/
	public static final int OFFER_FILTER_EVENT = 0x01;

	/**
	*Property to filter the offer list based on genre Id. 
	*/
    public static final int OFFER_FILTER_PROGRAM = 0x02;

    /**
	*Property to filter the offer list based on offer Id. If the offer is a package, then the list will contain all the program offer
	* in that package.
	*/
    public static final int OFFER_FILTER_PACKAGE = 0x03;

    private static final boolean featureEnabled = true;
	/**
	*Method to return the filter Object. This is to be used to set the filter properties.
	*/
	public static PPVOfferFilter getPPVOfferFilter(int type)
	{
//[FEATURE_MULTI_OFFER_START]//
        if(featureEnabled)
        {
		    return new PPVOfferFilterImpl(type);
        }
        else
//[FEATURE_MULTI_OFFER_END]//            
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_MULTI_OFFER);
        }
	}

	/**
	*Method to get the filter type
	*/

	public abstract int getPPVOfferFilterType();

	/**
	*Method to set the Event Filter 
	*@param EventLocator locator of the event of which the offers are required. 
	*@throws InvalidParameterException - if the event locator passed is null. 
	*/
	public abstract void setEventLocator(EventLocator evtLoc) throws InvalidParameterException;

	/**
	*Method to set the Package offer filter
	*@param offerId
	*/
	public abstract void setOfferId(int offerId);

    /**
	*Method to set the Genre ID for Program Offers In PPV Portal
	*@param Genre ID
	*/
	public abstract void setGenreId(int genreId);

	/**
	*Method to get the event Filter
	*@return EventLocator
	*/
	public abstract EventLocator getEventLocator();

	/**
	*Method to get the offer Filter
	*@return offerId
	*/
	public abstract int getOfferId();

    /**
    * Method to set the page number for the event list 
    * @param page number
    */
    public abstract void setPageNumber(int pageNumber);

    /**
    * Method to get the page number already set for event listing
    */
    public abstract int getPageNumber();

    /**
    *Method to get the genre Id used for filtering offers for PPV Portal
    */
    public abstract int getGenreId();

	
}
