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
 *  File Name           :  SIQueryRequest.java                   						*
 *  Author              :  Amit Goel                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Generic SI Query Request object    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   May 03 2007 16:50:14  $
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si;

import com.nds.core.epg.si.SIQueryRequestImpl;

/**
 * <p>
 * <code>SIQueryRequest</code> is the interface for managing the SI Query
 * request.
 * </p>
 * 
 * <p>
 * <code>SIQueryRequest</code> will provide the functionality like to cancel
 * the ongoing request, get the <code>EventList/OfferExtendedInfo</code> etc.
 * <p>
 */
public abstract class SIQueryRequest {

	/**
	 * <code>SIQueryRequest</code> being an abstract class, this method
	 * returns an instance of <code>SIQueryRequestImpl</code>
	 * 
	 * @param SIQueryFilter
	 *            filter - object of the filter to identify the type of request
	 * @return SIQueryRequest - object of <code>SIQueryRequestImpl</code>
	 */
	public static SIQueryRequest getSIQueryRequest(SIQueryFilter filter) {
		return new SIQueryRequestImpl(filter);
	}

	/**
	 * Returns the object of the Filter set for this request object.
	 * 
	 * @return SIQueryFilter - object of SIQueryFilter
	 */
	public abstract SIQueryFilter getSIQueryFilter();

}
