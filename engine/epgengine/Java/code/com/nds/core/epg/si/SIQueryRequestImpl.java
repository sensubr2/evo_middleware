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
 *  File Name           :  SIQueryRequestImpl.java                   						*
 *  Author              :  Amit Goel                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Generic SI Query Request Impl object    	*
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

import com.nds.epg.si.SIQueryFilter;
import com.nds.epg.si.SIQueryRequest;

/**
 * <p>
 * <code>SIQueryRequest</code> is the interface for managing the SI Query
 * request.
 * </p>
 * 
 * <p>
 * <code>SIQueryRequest</code> will provide the functionality like to
 * cancel the ongoing request, get the <code>EventList/OfferExtendedInfo</code> etc.
 * <p>
 */
public class SIQueryRequestImpl extends SIQueryRequest{

	private SIQueryFilter filter;

	public SIQueryRequestImpl(final SIQueryFilter filter) {
		this.filter = filter;
	}

	public SIQueryFilter getSIQueryFilter() {
		return filter;
	}

}
