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
 *  Task/Module Name    :  com.nds.core.epg.xtvsi                               *
 *  File Name           :  PurchaseHistoryEventImpl.java                        *
 *  Author              :  Gokulakrishnanr                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :                                                       *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.xtvsi;

import com.nds.epg.xtvsi.HistoryException;
import com.nds.epg.xtvsi.HistoryInfoList;
import com.nds.epg.xtvsi.PurchaseHistoryEvent;

/**
 * The Interface HistoryEvent.
 */
public class PurchaseHistoryEventImpl implements PurchaseHistoryEvent {

	private static final int ILLEGAL_HANDLE = -1;

	public int handle;
	public int numRecords;
	public int totalRecordCount;
	public boolean isFirstPage;
	public boolean isLastPage;

	protected PurchaseHistoryEventImpl() {
		this.handle = ILLEGAL_HANDLE;
		this.numRecords = 0;
		this.totalRecordCount = 0;
		this.isFirstPage = false;
		this.isLastPage = false;
	}

	protected PurchaseHistoryEventImpl(final int historyHandle,
			final int numRecords, final int totalRecordCount,
			final boolean isFirstPage, final boolean isLastPage) {
		this.handle = historyHandle;
		this.numRecords = numRecords;
		this.totalRecordCount = totalRecordCount;
		this.isFirstPage = isFirstPage;
		this.isLastPage = isLastPage;
	}

	public int getHandle() {
		return handle;
	}

	public int getRecordCount() {
		return numRecords;
	}

	public int getTotalRecordCount() {
		return totalRecordCount;
	}

	public boolean isBeginningOfHistoryReached() {
		return isFirstPage;
	}

	public boolean isEndOfHistoryReached() {
		return isLastPage;
	}

	public HistoryInfoList getHistoryInfoList() throws HistoryException {

		HEPHistoryInfoListImpl historyList = null;

		if (this.numRecords > 0) {
			historyList = new HEPHistoryInfoListImpl(handle, numRecords);
		} else {
			throw new HistoryException();
		}
		return historyList;
	}
}
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
