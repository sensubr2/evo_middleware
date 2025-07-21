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
 *  File Name               :  GlobalSearch23.java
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
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;




/***********************************************************************************************************
 * 1) set following filters:                                                                               *
 *    SearchField,source,search language,max results,time limit,search string,SortCriteria,criteriaFlags.  *
 * 2) start first global search  with valid lower case search string .                                     *             
 * 3) check for search complete notification received.                                                     *
 * 4) after SearchStatus.COMPLETED notification, retrieve  search result list                              *
 * 5) start second  global search  with valid upper case search string .                                   *      
 * 6) check for search complete notification received.                                                     *
 * 7) after SearchStatus.COMPLETED notification, retrieve  search result list                              *
 * 8) pass the test case , if both search result list is equal.                                            *                                                         
 *                                                                                                         *
 * ********************************************************************************************************/
public class GlobalSearch23 extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilterOne = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProviderOne = null;

	GlobalSearchManager gsManager = null;

	private String searchStringLowerCase;

	private int source;

	private int searchField;

	private TestCaseParam tcp;

	private boolean status = false;

	private int sortOrder;

	private int sortType;

	private boolean retrieveInitiated = false;

	private String language;

	private String searchStringUpperCase;

	private boolean list1Got;

	private GlobalSearchProvider gsProviderTwo;

	private GlobalSearchFilter gsFilterTwo;

	private boolean list2Got;

	private GlobalSearchResultList gsResultOne;

	private GlobalSearchResultList gsResultTwo;


	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Init started");
			tcp = param;
			gsFilterOne = GlobalSearchFilter.getGlobalSearchFilter();
			gsFilterTwo = GlobalSearchFilter.getGlobalSearchFilter();
			language = ParameterExtractor.getStringParamValue(tcp,
					"languageCode");
	
			searchStringLowerCase=GSAContantsforTestcases.SEARCH_STRING_FOR_VOD_CONTENT.toLowerCase();
			searchStringUpperCase=GSAContantsforTestcases.SEARCH_STRING_FOR_VOD_CONTENT.toUpperCase();
			
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");

			
			sortOrder = ParameterExtractor.getIntParamValue(tcp, "order");
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");
			
			/* first filter lower case string */
			
			TestLog.debug("Set First Filter");
			gsFilterOne.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
			gsFilterOne.setSearchLanguage(language);
			gsFilterOne.setSearchField(searchField);
			gsFilterOne.setSource(GSAContantsforTestcases.SOURCE_VOD);
			gsFilterOne.setSearchString(searchStringLowerCase);
			gsFilterOne.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);
			
			TestLog.debug("Set Second Filter");
			/* second filter upper case string */
			gsFilterOne.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
					gsFilterTwo.setSearchLanguage(language);
			gsFilterTwo.setSearchField(searchField);
			gsFilterTwo.setSource(GSAContantsforTestcases.SOURCE_VOD);
			gsFilterTwo.setSearchString(searchStringUpperCase);
			gsFilterOne.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);
			
			/* Sort Filter. */
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(sortOrder);
			sortCriteria.setType(sortType);
			gsManager = GlobalSearchManager.getInstance();
			gsProviderOne = gsManager.getGlobalSearchProvider(gsFilterOne,
					sortCriteria, this);
			gsProviderTwo = gsManager.getGlobalSearchProvider(gsFilterTwo,
					sortCriteria, this);
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception raised in init()");
			status = false;
		}

		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status == true) {
			try {
				gsProviderOne.startSearch();
			} catch (GlobalSearchException e) {
				TestLog
						.debug("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status == true)
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);

		TestLog.debug("init ended");
		return status;
	}

	public void execute() {

		TestLog.debug("Execute started");
		if (list1Got && list2Got) {

			if (GlobalSearchSuite.compareGlobalSearchResults(gsResultOne, gsResultTwo)) {
				TestLog.debug("TestCase Pass");
				setResult(PASS);
			} else {
				TestLog.debug("TestCase FAIL");
				setResult(FAIL);
			}
		} else {
			TestLog.debug("Not got both list");
		}
		try {
			gsProviderOne.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		try {
			gsProviderTwo.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}

		TestLog.debug("Execute ended");
	}

	public void unInit() {
		gsFilterOne = null;
		sortCriteria = null;
		gsProviderOne = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchError : callback");
		GlobalSearchSuite.printGlobalSearchErroStatus(status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("onGlobalSearchRetrieval : callback");
		if (list1Got == false) {
			try {
				gsResultOne = globalSearchProvider.getSearchResultList();
				int size = gsResultOne.size();
				list1Got = true;
				TestLog.debug("First list got . Size is " + size);

			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException : while getting results"
						+ e.getMessageId());
				list1Got = false;
			}

			try {
				gsProviderTwo.startSearch();
				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException : while getting results"
						+ e.getMessageId());
			}

		} else {
			try {
				gsResultTwo = globalSearchProvider.getSearchResultList();
				int size = gsResultTwo.size();

				list2Got = true;
				TestLog.debug("Second list got . Size is " + size);
				stall(0);
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException : while getting results"
						+ e.getMessageId());
				list2Got = false;

			}

		}

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		TestLog.debug("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.debug("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.debug("SEARCH INITIATED");

		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.debug("SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS && retrieveInitiated == false) || (status == SearchStatus.COMPLETED))) {
			/* Retrieve first page. */

			retrieveStatus = GlobalSearchSuite.getPage(
					GlobalSearchSuite.PAGE_SIZE, RetrievalDirection.FIRST_PAGE,
					globalSearchProvider);
			retrieveInitiated=true;
			TestLog.info(" :onGlobalSearchStart() retrievalSucess "
					+ retrieveStatus);

			if (retrieveStatus) {
				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			} else {
				stall(GlobalSearchSuite.CLEAR_TIMER);
			}

		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStop : callback");
	}

}
