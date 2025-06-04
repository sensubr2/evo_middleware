/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.testcases.interactiveXpush
 *  File Name               :   XpushInteractiveTestCase1.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.InteractiveXpush;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVCollectionFilter;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVCollectionInfoList;
import com.nds.epg.xtvsi.XTVManager;

/**
 * 
 * Xpush collection list should be non empty
 * 
 */
public class XpushInteractiveTestCase1 extends TestCase {

	private XTVCollectionInfoList xtvCollectionInfoList;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("[XpushInteractiveTestCase1] [init] ");
		return true;
	}

	public void execute() {

		XTVCollectionFilter xtvCollectionFilter = XTVCollectionFilter
				.getXTVCollectionFilter();
		xtvCollectionFilter
				.setCollectionType(XTVCollectionInfo.COLLECTION_TYPE_XPUSH);
		xtvCollectionFilter
				.setSortType(XTVCollectionInfo.COLLECTION_SORT_TYPE_NAME);
		try {
			xtvCollectionInfoList = XTVManager.getInstance()
					.getXTVCollectionInfoList(xtvCollectionFilter);
			if (xtvCollectionInfoList != null
					&& xtvCollectionInfoList.size() > 0) {
				TestLog
						.debug("[XpushInteractiveTestCase1] [execute] The size of the list is "
								+ xtvCollectionInfoList.size());
				setResult(PASS);
			} else {
				TestLog
						.debug("[XpushInteractiveTestCase1] [execute] The size of the xpush collection list is 0");
				setResult(FAIL);
			}

		} catch (IllegalArgumentException e) {
			TestLog.debug("Err: IllegalArgumentException" + e.getMessage());
			setResult(FAIL);

		} catch (BookingException e) {
			TestLog.debug("Err: BookingException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}

	}

	public void unInit() {
		TestLog.debug("[XpushInteractiveTestCase1] [unInit] ");
		xtvCollectionInfoList = null;
	}

}
