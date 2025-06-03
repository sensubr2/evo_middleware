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
 *  File Name               :   XpushInteractiveTestCase2.java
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
import com.nds.epg.xtvsi.XTVCollectionFilter;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVCollectionInfoList;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVManager;

/**
 * 
 * Query for XtvCollectionInfoList with Push Interactive Genre and with Negate
 * option(TRUE)
 * 
 */
public class XpushInteractiveTestCase2 extends TestCase {

	private XTVCollectionInfoList xtvCollectionInfoList;
	private boolean isValidResponseFound;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("[XpushInteractiveTestCase2] [init] ");
		return XpushUtils.isXpushGroupInformationPresent();
	}

	public void execute() {
		try {
			XTVCollectionFilter xtvCollectionFilter = XTVCollectionFilter
					.getXTVCollectionFilter();
			DVBEventCategory dvbEventCategory = (DVBEventCategory) DVBEventCategory
					.getDVBEventCategory(XpushUtils.PUSH_INTERACTIVE_CATEGORY,
							XpushUtils.SUB_CATEGORY);
			xtvCollectionFilter.setEventFilterCategory(dvbEventCategory);
			xtvCollectionFilter
					.setCollectionType(XTVCollectionInfo.COLLECTION_TYPE_XPUSH);
			xtvCollectionFilter.negateEventFilterCategory(true);
			xtvCollectionFilter.setMinimumNumOfRecordedEpisodes(1);
			xtvCollectionInfoList = XTVManager.getInstance()
					.getXTVCollectionInfoList(xtvCollectionFilter);
			isValidResponseFound = true;
			if (xtvCollectionInfoList != null
					&& xtvCollectionInfoList.size() > 0) {

				for (int collectionIndex = 0; collectionIndex < xtvCollectionInfoList
						.size(); collectionIndex++) {
					XTVCollectionInfo currentPushElement = (XTVCollectionInfo) xtvCollectionInfoList
							.elementAt(collectionIndex);
					XTVEventList pushElementEventList = (XTVEventList) currentPushElement
							.getXTVEventList(
									XTVEventFilter.getXTVEventFilter(),
									SortType.EVENT_START_TIME);

					if (isValidResponseFound) {
						isValidResponseFound = false;
					} else {
						TestLog
								.debug("[XpushInteractiveTestCase2] [execute] Category not found in the said Collection  "
										+ ((XTVCollectionInfo) xtvCollectionInfoList
												.elementAt(collectionIndex - 1))
												.getCollectionTitle());
						break;
					}
					if (pushElementEventList != null
							&& pushElementEventList.size() > 0) {
						for (int pushElementIndex = 0; pushElementIndex < pushElementEventList
								.size(); pushElementIndex++) {

							XTVEvent currentPushEvent = (XTVEvent) pushElementEventList
									.elementAt(pushElementIndex);

							int currentEventCategory = ((DVBEventCategory) currentPushEvent
									.getEventCategory()).getMainCategory();
							TestLog
									.debug("[XpushInteractiveTestCase2] [execute] "
											+ currentEventCategory);

							if (currentEventCategory != XpushUtils.PUSH_INTERACTIVE_CATEGORY) {
								isValidResponseFound = true;
								break;
							}

						}
					} else {
						TestLog
								.debug("[XpushInteractiveTestCase2] [execute] Not enough events to perform validation ");
						isValidResponseFound = false;

					}

				}
				if (isValidResponseFound) {
					setResult(PASS);
				} else {
					TestLog
							.debug("[XpushInteractiveTestCase3] [execute] No events with genere  XpushUtils.PUSH_INTERACTIVE_CATEGORY"
									+ XpushUtils.PUSH_INTERACTIVE_CATEGORY
									+ "found");
					setResult(FAIL);
				}
			} else {
				TestLog
						.debug("[XpushInteractiveTestCase2] [execute] Xpush Signup list is empty");
				setResult(FAIL);
			}
		} catch (BookingException e) {
			TestLog.debug("Err: BookingException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}

	}

	public void unInit() {
		TestLog.debug("[XpushInteractiveTestCase2] [unInit] ");
		xtvCollectionInfoList = null;
	}

}
