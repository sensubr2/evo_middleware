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
package com.nds.core.epg.si;

import com.nds.epg.si.SIQueryResponse;

/**
 * <p>
 * <code>SIQueryResponse</code> is the interface for managing the SI Query
 * request.
 * </p>
 * 
 * <p>
 * <code>SIQueryResponse</code> will provide the functionality like to cancel
 * the ongoing request, get the <code>EventList/OfferExtendedInfo</code> etc.
 * <p>
 */
public class SIQueryResponseImpl implements SIQueryResponse {

	protected int queryHandle;

	/**
	 * Default constructor
	 */
	public SIQueryResponseImpl() {
		/* Default Constructor */
	}

	/**
	 * Method returns the response status for the request.
	 * 
	 * @return
	 */
	public SIQueryResponseImpl(final int queryHandle) {
		this.queryHandle = queryHandle;
	}

}
