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
 *  File Name               :   XpushInteractiveTestCase5.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.InteractiveXpush;

import com.nds.droid.app.testcases.xpush.XpushUtils;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.SortType;
import com.nds.epg.system.DiskPartitionType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/**
 * 
 * To verify all the Xpush content is stored in the network quota of the hard
 * drives
 * 
 */
public class XpushInteractiveTestCase5 extends TestCase {

	private XTVEventList xpushEventList;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("[XpushInteractiveTestCase5] [init] ");
		return XpushUtils.isXpushGroupInformationPresent();
	}

	public void execute() {
		try {
			XTVEventFilter xtvEventFilter = (XTVEventFilter) XTVEventFilter
					.getXTVEventFilter();
			xtvEventFilter.setXTVFilterType(XTVFilterType.XPUSH_ALL);
			xtvEventFilter.negateEventFilterCategory(false);
			xpushEventList = (XTVEventList) XTVManager.getInstance()
					.getXTVEventList(xtvEventFilter, SortType.EVENT_START_TIME);
			int currentPushElementCount;
			for (currentPushElementCount = 0; currentPushElementCount < xpushEventList
					.size(); currentPushElementCount++) {
				XTVEvent currentXpushEvent = (XTVEvent) xpushEventList
						.elementAt(currentPushElementCount);

				if (currentXpushEvent.getEventDiskPartionType() != DiskPartitionType.NETWORK) {
					TestLog
							.debug("[XpushInteractiveTestCase5] [execute] Xpush event is not stored in the network quota");
					setResult(FAIL);
					break;
				}
			}

			if (currentPushElementCount == xpushEventList.size()) {
				setResult(PASS);
			}

		} catch (BookingException e) {
			TestLog.debug("Err: BookingException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog.debug("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}

	}

	public void unInit() {
		TestLog.debug("[XpushInteractiveTestCase5] [unInit] ");
		xpushEventList = null;
	}

}
