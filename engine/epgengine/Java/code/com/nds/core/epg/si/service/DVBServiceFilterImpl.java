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
 *  Task/Module Name    :  com.nds.core.epg.si.service							*
 *  File Name           :  DVBServiceFilterImpl.java           					*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.5  $$Author:   rajeshj  $$Date:   14 Jun 2007 13:18:42  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.service;

import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceFilter;

/**
 * <p>
 * <code>DVBServiceFilterImpl</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>DVBServiceFilterImpl</code> will implements the
 * <code>DVBServiceFilter</code> interface.
 * </p>
 *
 */
public class DVBServiceFilterImpl extends DVBServiceFilter {

	public DVBServiceFilterImpl() { 
		/* Default Constructor */
	}

	public DVBServiceFilterImpl(final ServiceFilter filter)
			throws InvalidServiceFilterException {
		this.windowDvbServiceTypeMask = ((DVBServiceFilterImpl) filter).windowDvbServiceTypeMask;
		this.windowStartChannelNumber = ((DVBServiceFilterImpl) filter).windowStartChannelNumber;
		this.windowEndChannelNumber = ((DVBServiceFilterImpl) filter).windowEndChannelNumber;
		this.windowNumberOfService = ((DVBServiceFilterImpl) filter).windowNumberOfService;
		this.windowServiceGroupSortId = ((DVBServiceFilterImpl) filter).windowServiceGroupSortId;
		this.windowNetworkTypeFilterMask = ((DVBServiceFilterImpl) filter).windowNetworkTypeFilterMask;
		this.windowFavouriteUserIDMask = ((DVBServiceFilterImpl) filter).windowFavouriteUserIDMask;
		this.windowOtherNetworkServiceSourceMask = ((DVBServiceFilterImpl) filter).windowOtherNetworkServiceSourceMask;
		this.windowServiceFilterMaskId = ((DVBServiceFilterImpl) filter).windowServiceFilterMaskId;
		this.windowServiceCategory = ((DVBServiceFilterImpl) filter).windowServiceCategory;
	}
}
