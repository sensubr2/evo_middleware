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
 *  File Name           :  PPVPackageOffer.java                   						*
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


/**
* <code> PPVOffer </code> is an interface to be used by EPG to get the details
* regarding one particular offer
**/
public interface PPVPackageOffer extends PPVOffer
{

	
	/**
	*Method to get the details of the package offer.
	*@return list of program offers contained in this package. returns null if it is program offer.
	*/

	public PPVOfferList getProgramOffersInPackage();

	
}

