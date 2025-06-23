//[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
/* ******************************************************************************
 *           Copyright (c) 2011       : NDS                                     *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  HEPHistoryInfoFilterImpl.java                        *
 *  Author              :  Gokulakrishnanr                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :                                                       *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.xtvsi;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.xtvsi.HEPHistoryInfoFilter;
import com.nds.epg.xtvsi.HistoryInfoFilter;

public class HEPHistoryInfoFilterImpl extends HEPHistoryInfoFilter {

	private final HistoryInfoFilter historyInfoFilter = new HistoryInfoFilterImpl();
	private String uri; // default value is null
	private int historyType; // default value is 0

	public String getPurchaseHistoryURI() {
		return uri;
	}
	public void setPurchaseHistoryURI(final String historyQueryStr){
		if (historyQueryStr == null) {
			throw new NullPointerException();
		}
		this.uri = historyQueryStr;
	}

	public int getHistoryType() {
		return historyType;
	}

	public void setHistoryType(final int type){
		if ((type >= HEPHistoryInfoFilter.HISTORY_TYPE_DOMAIN)
				&& (type <= HEPHistoryInfoFilter.HISTORY_TYPE_DEVICE)) {
			this.historyType = type;
		} else {
			throw new IllegalArgumentException();
		}
	}

	public int getContentType() {
		return historyInfoFilter.getContentType();
	}

	public void setContentType(final int contentType)
			throws InvalidParameterException {
		historyInfoFilter.setContentType(contentType);
	}

	public int getMaxRecordCount() {
		return historyInfoFilter.getMaxRecordCount();
	}
	public void setMaxRecordCount(final int recordCount) {
		historyInfoFilter.setMaxRecordCount(recordCount);
	}

	public int getViewType() {
		return historyInfoFilter.getViewType();
	}

	public void setViewType(final int viewType) throws InvalidParameterException {
		historyInfoFilter.setViewType(viewType);
	}
	
	public void setEntitlementType(final int entitlementType) {
		historyInfoFilter.setEntitlementType(entitlementType);
	}

	public int getEntitlementType() {
		return historyInfoFilter.getEntitlementType();
	}

	public void setExpirationStatus(final int expirationStatus) {
		historyInfoFilter.setExpirationStatus(expirationStatus);
	}

	public int getExpirationStatus() { 
		return historyInfoFilter.getExpirationStatus(); //Get Expiration Status.
	}
	
}
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
