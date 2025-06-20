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
 *  File Name           :  PPVOffer.java                   						*
 *  Author              :  Amit Goel                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  PPV Offer Object       	*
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

import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;

/**
* <code> PPVOffer </code> is an interface to be used by EPG to get the details
* regarding one particular offer
**/
public interface PPVOffer
{
    /**
    *   value for package offer
    */
	public final int PACKAGE_OFFER = 0;

    /**
    *   value for program offer
    */
	public final int PROGRAM_OFFER = 1;
    
	/**
	* This is a method to get the offer name.
	* @return String - offer Name
	*/
	public String getOfferName();

	/**
	*Method to get offer name.
	*@return DVBString-to get the name string and its corresponding characterset.
	* @throws InvalidDVBStringException
	*/
	public DVBString getOfferNameDVBString();


	/**
	* Method to get the offer price.
	* @return String - offer price
	*/
	public String getOfferPrice();

    /**
    * Method to get the last broadcast day
    */
	public int getLastBroadcastDay();

    /**
    * Method to get the last broadcast time
    */
	public int getLastBroadcastTime();

    /**
    * Method to get the copy protection flag
    * @return int - 1 if true, 0 otherwise
    */
	public int getCopyProtectionFlag();

    /**
    * Method to get the genre code
    * @return int - genre code
    */
	public int getGenreCode();

	/** Method to get the type of Offer : ProgramOffer/PackageOffer     
    *@return int - type of offer
    */
	public int getOfferType();

	/** Method to get the number of items contained in the offer. 
	* it will be number of events in case of program offer 
	* and number of offers in case of package offer 
	* @return int - bnumber of items in this offer
	*/
	public int getNumOfItemsInThisOffer();

	/**
	* Method to get the FECM
	* @return byte[]- fecm byte array
	*/
	public byte[] getFECM();

	/**
	*Method to get the offer reference for OPPV . It will be the offer event code
	*@return String - offer reference
	*/
	public String getOfferReference();

	/**
	* Method to get the offer Id.
	*@return int - offer id
	*/
	public int getOfferId();

    /**
    *Method to get the list of events for an offer.
    *@param int - startIndex of the list
    *@param int - number of events to retrieve
    *@throws InvalidParameterException, InvalidLocatorException
    *@return PPVOfferEventList - list of events
    */

    public PPVOfferEventList getEventsInThisOffer(int startIndex, int numberOfEvents) throws InvalidParameterException,InvalidLocatorException;
    
}

