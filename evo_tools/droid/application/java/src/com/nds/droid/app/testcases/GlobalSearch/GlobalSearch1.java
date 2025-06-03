/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS  EPG Engine DROID
 *  Task/Module Name   		:  GlobalSearch
 *  File Name               :  GlobalSearch1.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;

/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField, source , search language ,max results , time limit ,  SortCriteria.    *
 * 2) start Global Search with valid search string wait for notification.                                 *             
 * 3) check for search complete notification received.                                                    *
 * 4) pass the test case if Search Notification is SearchStatus.COMPLETED.                                *
 *                                                                                                        *
 * ********************************************************************************************************/
public class GlobalSearch1 extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;
	SortCriteria sortCriteria = null;
	GlobalSearchProvider gsProvider = null;
	GlobalSearchManager gsManager = null;

	private String searchString;
	private int source;
	private String languageCode;
	private int searchField;

	private int sortType;
	private int order;
	private boolean searchCompleted;
	private TestCaseParam tcp;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Init started");
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			searchString = ParameterExtractor.getStringParamValue(tcp,
					"searchString");
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			languageCode = ParameterExtractor.getStringParamValue(tcp,
					"languageCode");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			order = ParameterExtractor.getIntParamValue(tcp, "order");
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");

			gsFilter.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
			gsFilter.setSearchField(GSAContantsforTestcases.SEARCH_FIELD_ALL_STRING_FIELDS);
			gsFilter.setSearchLanguage(GSAContantsforTestcases.LANGUAGE_ENGLISH);
			gsFilter.setSource(GSAContantsforTestcases.SOURCE_ALL);
			gsFilter.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);
			gsFilter.setRegionId(GSAContantsforTestcases.REGION_ID);
			
			try {
				gsFilter.setSearchString(GSAContantsforTestcases.SEARCH_STRING_FOR_RECORDED_CONTENT);
			} catch (IllegalArgumentException e) {
				TestLog
						.debug("IllegalArgumentException() is thrown while setString(). Hence ignore the exception as it is not importance.");
			}

			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(order);
			sortCriteria.setType(sortType);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception in init()");
			status = false;
		}

		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			try {
				gsProvider.startSearch();
			} catch (GlobalSearchException e) {
				TestLog
						.debug("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}
		searchCompleted = false;
		if (status) {
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		}

		return status;

	}

	public void execute() {
		TestLog.debug("Execute started");
		if (searchCompleted == true) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase FAIL");
			setResult(FAIL);
		}

		/* destroy the search session as it is of no more in use. */
		try {
			gsProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e1) {
			TestLog
					.debug("GlobalSearchException raised: while search disposing"
							+ e1.getMessageId());
		}

		TestLog.debug("Execute ended");
	}

	public void unInit() {
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback");

		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchError : callback: status: " + status);

		GlobalSearchSuite.printGlobalSearchErroStatus(status);
		
				stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("onGlobalSearchRetrieval : callback");
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStart : callback");
		if (status == SearchStatus.INITIATED) {
			TestLog.debug("SEARCH INITIATED");

		} else if (status == SearchStatus.IN_PROGRESS) {
			TestLog.debug("SEARCH IN_PROGRESS");

		} else if (status == SearchStatus.COMPLETED) {
			searchCompleted = true;
			TestLog.debug("SEARCH COMPLETED");
			stall(0);
		}

	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.debug("onGlobalSearchStop : callback");

		/* destroy the search session as it is of no more in use. */
		try {
			globalSearchProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e1) {
			TestLog
					.debug("GlobalSearchException raised: while search disposing"
							+ e1.getMessageId());
		}
	}
}
