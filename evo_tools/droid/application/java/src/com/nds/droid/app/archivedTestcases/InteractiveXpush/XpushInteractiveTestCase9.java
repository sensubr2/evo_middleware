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
 *  File Name               :   XpushInteractiveTestCase9.java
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
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/**
 * 
 * Query for Xtv Event list with the PUSH_INTERACTIVE_CATEGORY Genre and with
 * Negate option(false)
 * 
 */
public class XpushInteractiveTestCase9 extends TestCase {

	private boolean isInvalidResponseFound;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("[XpushInteractiveTestCase9] [init] ");
		return XpushUtils.isXpushGroupInformationPresent();
	}

	public void execute() {
		XTVEventFilter eventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		eventFilter.setXTVFilterType(XTVFilterType.XPUSH_ALL);
		DVBEventCategory dvbEventCategory = (DVBEventCategory) DVBEventCategory
				.getDVBEventCategory(XpushUtils.PUSH_INTERACTIVE_CATEGORY,
						XpushUtils.SUB_CATEGORY);

		XTVEventList xtvEventList;
		try {
			eventFilter.setEventFilterCategory(dvbEventCategory);
			eventFilter.negateEventFilterCategory(false);
			xtvEventList = (XTVEventList) XTVManager.getInstance()
					.getXTVEventList(eventFilter, SortType.EVENT_START_TIME);
			if (xtvEventList != null && xtvEventList.size() > 0) {

				for (int currentPushElementIndex = 0; currentPushElementIndex < xtvEventList
						.size(); currentPushElementIndex++) {
					XTVEvent currentPushEvent = (XTVEvent) xtvEventList
							.elementAt(currentPushElementIndex);
					DVBEventCategory retrievedDvbEventCategory = (DVBEventCategory) currentPushEvent
							.getEventCategory();
					int mainCategory = retrievedDvbEventCategory
							.getMainCategory();
					int subCategory = retrievedDvbEventCategory
							.getSubCategory();

					if (mainCategory != XpushUtils.PUSH_INTERACTIVE_CATEGORY) {
						TestLog
								.debug("[XpushInteractiveTestCase9] [execute] The retrieved push event found does not match with the category "
										+ XpushUtils.SUB_CATEGORY
										+ "Sub category"
										+ XpushUtils.PUSH_INTERACTIVE_CATEGORY);

						TestLog
								.debug("[XpushInteractiveTestCase9] [execute] Main Category"
										+ mainCategory
										+ "Sub Category"
										+ subCategory);
						isInvalidResponseFound = true;
					}
				}

				if (isInvalidResponseFound) {
					setResult(FAIL);
				} else {
					setResult(PASS);
				}

			} else {
				TestLog
						.debug("[XpushInteractiveTestCase9] [execute] No Xpush events found");
				setResult(FAIL);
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
		TestLog.debug("[XpushInteractiveTestCase9] [unInit] ");
	}
}
