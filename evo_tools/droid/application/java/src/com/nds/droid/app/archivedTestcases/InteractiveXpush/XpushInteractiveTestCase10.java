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
 *  File Name               :   XpushInteractiveTestCase10.java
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
import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/**
 * 
 * Query for Xtv Event list without XpushInteractive Genre and with Negate
 * option(FALSE)
 * 
 */
public class XpushInteractiveTestCase10 extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("[XpushInteractiveTestCase10] [init] ");
		return XpushUtils.isXpushGroupInformationPresent();
	}

	public void execute() {
		XTVEventFilter eventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		eventFilter.setXTVFilterType(XTVFilterType.XPUSH_ALL);
		DVBEventCategory dvbEventCategory = (DVBEventCategory) DVBEventCategory
				.getDVBEventCategory(XpushUtils.PUSH_INTERACTIVE_CATEGORY,
						XpushUtils.SUB_CATEGORY);

		XTVEventList pushInteractiveEventList, normalXpushEventList, xpushEventList;
		try {
			eventFilter.setEventFilterCategory(dvbEventCategory);
			eventFilter.negateEventFilterCategory(false);
			pushInteractiveEventList = (XTVEventList) XTVManager.getInstance()
					.getXTVEventList(eventFilter, SortType.EVENT_START_TIME);
			eventFilter.negateEventFilterCategory(true);
			normalXpushEventList = (XTVEventList) XTVManager.getInstance()
					.getXTVEventList(eventFilter, SortType.EVENT_START_TIME);

			int totalPushEvents = pushInteractiveEventList.size()
					+ normalXpushEventList.size();

			TestLog
					.debug("[XpushInteractiveTestCase10] [execute] Push Interactive count"
							+ pushInteractiveEventList.size()
							+ "Normal Push count "
							+ normalXpushEventList.size());

			XTVEventFilter filterWithoutCategorySet = (XTVEventFilter) XTVEventFilter
					.getXTVEventFilter();
			filterWithoutCategorySet.setXTVFilterType(XTVFilterType.XPUSH_ALL);
			filterWithoutCategorySet.negateEventFilterCategory(false);
			xpushEventList = (XTVEventList) XTVManager.getInstance()
					.getXTVEventList(filterWithoutCategorySet,
							SortType.EVENT_START_TIME);
			TestLog
					.debug(" [XpushInteractiveTestCase10] [execute] Size of the event list without the category set is "
							+ xpushEventList.size());
			if (totalPushEvents != xpushEventList.size()) {
				TestLog
						.debug("[XpushInteractiveTestCase10] [execute] Mismatch in the retrieved list expected count is "
								+ xpushEventList.size()
								+ "Filterd data count"
								+ totalPushEvents);
				setResult(FAIL);
			} else {
				setResult(PASS);
			}

		} catch (InvalidParameterException e) {
			TestLog.debug("Err: InvalidParameterException" + e.getMessage());
			setResult(FAIL);

		} catch (BookingException e) {
			TestLog.debug("Err: BookingException" + e.getMessage());
			setResult(FAIL);

		}

	}

	public void unInit() {
		TestLog.debug("[XpushInteractiveTestCase10] [unInit] ");
	}

}
