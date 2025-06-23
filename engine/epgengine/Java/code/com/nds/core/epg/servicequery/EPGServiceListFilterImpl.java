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
 *  Task/Module Name    :  com.nds.core.epg.servicequery						*
 *  File Name           :  EPGServiceListFilterImpl.java    					*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.5  $$Author:   surendras  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
package com.nds.core.epg.servicequery;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;

public class EPGServiceListFilterImpl extends EPGServiceListFilter {
	private int windowListTypeMask = 0;
	private int windowListSubTypeMask = 0;

	public int getListType() {
		return this.windowListTypeMask;
	}

	public void setListType(final int listType) throws InvalidParameterException {
		this.windowListTypeMask = listType;
        if (this.windowListSubTypeMask == 0)
            this.windowListSubTypeMask = EPGServiceListFilter.LIST_SUB_TYPE_VALID;
		this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_LIST_TYPE_MASK;
	}

	public int getListSubType() {
		return this.windowListSubTypeMask;
	}

	public void setListSubType(final int listSubType) throws InvalidParameterException {
        if (this.windowListTypeMask == 0)
            this.windowListTypeMask = EPGServiceListFilter.LIST_TYPE_AUTO;
		this.windowListSubTypeMask = listSubType;
		this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_LIST_TYPE_MASK;
	}
}
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//