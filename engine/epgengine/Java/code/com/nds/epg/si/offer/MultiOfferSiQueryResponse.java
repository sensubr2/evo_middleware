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
package com.nds.epg.si.offer;

import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.SIQueryResponse;
import com.nds.epg.appbase.DVBString;

/**
 * <p>
 * <code>SIQueryResponse</code> is the interface for managing the SI Query
 * request.
 * </p>
 * 
 * <p>
 * <code>SIQueryResponse</code> will provide the functionality like to
 * cancel the ongoing request, get the <code>EventList/OfferExtendedInfo</code> etc.
 * <p>
 */
public interface MultiOfferSiQueryResponse extends SIQueryResponse{

    /**
    * Method to return the offer description.
    * @returns String - offer description
    * @throws DataNotAvailableException - if there is any error on the native side
    */
	public String getOfferDescription() throws DataNotAvailableException;

    /**
    * Method to return the offer description.
    * @returns DVBString - to get offer description and its DVB character set.
    * @throws DataNotAvailableException - if there is any error on the native side
    */
	public DVBString getOfferDescriptionDVBString() throws DataNotAvailableException;

	
}


