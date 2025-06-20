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
 *  File Name           :  HEPHistoryInfoListImpl.java                          *
 *  Author              :  Gokulakrishnanr                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :                                                       *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.xtvsi;

import java.util.NoSuchElementException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.xtvsi.HEPHistoryInfo;
import com.nds.epg.xtvsi.HEPHistoryInfoList;
import com.nds.epg.xtvsi.HistoryException;

public class HEPHistoryInfoListImpl extends HistoryInfoListImpl implements
		HEPHistoryInfoList {
	private int handle = -1;
	private int totalSize = 0;

	public HEPHistoryInfoListImpl() {
		/* Default Constructor */
	}

	public HEPHistoryInfoListImpl(final int historyHandle, final int recordCount) throws HistoryException {
		if (recordCount > 0) {
			int retVal;
			this.handle = historyHandle;
			this.totalSize = recordCount;

			// Add to the object vector, the object corresponding to the
			// property type starting from the page start index and page
			// size.
			for (int count = 0; count < this.totalSize; count++) {
				try {
					this.add(new HEPHistoryInfoImpl());
				} catch (Exception e1) {
					retVal = JNI.ERROR;
					break;
				}
			}
			retVal = natGetHEPHistoryInfoList(this.handle,
					this.getListObjectArray(), this.totalSize);

			if (retVal == JNI.ERROR) {
				throw new HistoryException();
			}
		}
	}

	public Object previous() throws NoSuchElementException {
		return (HEPHistoryInfo) (super.previous());
	}

	public Object elementAt(final int index) throws NoSuchElementException {
		return (HEPHistoryInfo) (super.elementAt(index));
	}

	public Object getCurrentElement() throws NoSuchElementException {
		return (HEPHistoryInfo) (super.getCurrentElement());
	}

	public Object next() throws NoSuchElementException {
		return (HEPHistoryInfo) (super.next());
	}

	/* Native Methods. */
	private static native int natGetHEPHistoryInfoList(int historyHandle,
			Object[] listObjectArray, int numOfElements);
}
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
