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
 *  File Name               :  GlobalSearch20.java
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



/***********************************************************************************************************
 * 1) set following filters:                                                                               *
 *    SearchField,source,search language,max results,time limit,search string,SortCriteria,criteriaFlags.  *
 * 2) start global search  get a result and acquire a previous page .                                      *             
 * 3) check for search complete notification received.                                                     *
 * 4) after SearchStatus.COMPLETED notification, stop search wait for onGlobalSearchStop .                 *
 * 5) After getting Search Stop Success notification,dispose  search session wait for onGlobalSearchClose  *      
 * 6) on search session close,  retrieve search result.                                                    *                       
 * 7) pass the test case , if GlobalSearchException is thrown while getting Search result.                 *                                                         
 *                                                                                                         *
 * ********************************************************************************************************/
public class GlobalSearch20 extends TestCase implements GlobalSearchListener {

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
	private boolean searching;
	private boolean searchCompletedNotification;
	private TestCaseParam tcp;
	private boolean status;
	private boolean exceptionRaised;


	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Init started");
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			source = ParameterExtractor.getIntParamValue(tcp, "source");
            searchString=GlobalSearchSuite.GS_FIRST_SEARCH_STRING; 
			languageCode = ParameterExtractor.getStringParamValue(tcp,
					"languageCode");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			order = ParameterExtractor.getIntParamValue(tcp, "order");
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");
			gsFilter.setSearchField(GSAContantsforTestcases.SEARCH_FIELD_TITLE);
			gsFilter.setSearchLanguage(GSAContantsforTestcases.LANGUAGE_ENGLISH);
			gsFilter.setSource(GSAContantsforTestcases.SOURCE_VOD);
			try {
				gsFilter.setSearchString(GSAContantsforTestcases.SEARCH_STRING_FOR_VOD_CONTENT);
			} catch (IllegalArgumentException e) {
				TestLog
						.debug("IllegalArgumentException() is thrown while setString(). Hence ignore the exception as it is not importance.");
			}
			gsFilter.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(GSAContantsforTestcases.SORT_ORDER);
			sortCriteria.setType(GSAContantsforTestcases.SORT_TYPE);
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
		searchCompletedNotification = false;
		if (status) {
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		}

		return status;

	}

	public void execute() {
		TestLog.debug("Execute started");

		if (searching) {
			try {
				gsProvider.stopSearch();
				/* Wait for the stop to get completed. */
				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			} catch (GlobalSearchException e1) {
				TestLog.debug("GlobalSearchException raised: while search stop"
						+ e1.getMessageId());
			}

		}

		if (searchCompletedNotification) {
			/* destroy the search session as it is of no more in use. */
			try {
				gsProvider.dispose();
				/* Wait for the dispose to get completed. */
				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			} catch (GlobalSearchException e1) {
				TestLog
						.debug("GlobalSearchException raised: while search disposing"
								+ e1.getMessageId());
			}
		}

		TestLog.debug("Execute ended");
	}

	public void unInit() {
		TestLog.info("unint started");
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
		TestLog.info("unint ended");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback " + status);

		try {
			/* Get search result after disposing search */
			gsProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			/* exception should raise */
			TestLog
					.info("GlobalSearchException : while getting search result without starting search "
							+ e.getMessageId());
			exceptionRaised = true;
			stall(0);
		}

		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase FAIL : exception not raised");
			setResult(FAIL);
		}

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
			searching = true;
		} else if (status == SearchStatus.IN_PROGRESS) {

			TestLog.debug("SEARCH IN_PROGRESS");
			searching = true;
		} else if (status == SearchStatus.COMPLETED) {
			searching = false;
			searchCompletedNotification = true;
			TestLog.debug("SEARCH COMPLETED");
			/* stop timer if search completed */
			stall(0);
		}

	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("SEARCH STOP_SUCCESS");
		TestLog.debug("onGlobalSearchStop : callback " + status);
		stall(0);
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
